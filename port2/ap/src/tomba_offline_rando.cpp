/* Solo Randomizer: Tomba's items shuffled without an Archipelago server.
 * The launcher's Solo Randomizer window makes the seed (seed, options,
 * Generate, spoiler log); the mod tomba.solo-randomizer switches it on.
 *
 * The seed is made here, in the game: tomba_offline_rando_data.inc holds the
 * apworld's whole logic (tools/archipelago/gen_offline_rando.py records it
 * from the apworld's own code, once for each combination of the options this
 * mod offers), and an assumed fill like Archipelago's places the items so the
 * game can always be finished and every location reached.
 *
 * Playing it needs nothing new from the game side: this mod stands in for the
 * server (tombaap::set_offline). The Archipelago client then works as it does
 * for a real one-player room: it sends the checks it sees, and this answers
 * each with the item placed there, from the same queues.
 *
 * Which seed a save plays is kept in the save itself: eight spare bytes of the
 * inventory table (item ids 0xE8-0xEF, never used by the game; every one of 47
 * play-tested saves had them 0) hold a marker, the option bits, the seed and a
 * number for this playthrough. A new game takes the window's seed (or a random
 * one with its options); Continue takes what its save says. The checks made so
 * far, in order (the item list a server would keep), are in
 * saves/solo_randomizer/; the newest seed's spoiler log is in "Spoiler Log".
 *
 * The Archipelago client plays the seed: from the Archipelago mod's plugin
 * when that mod is on, from this mod's when it is off (so the Archipelago
 * mod is not needed). A real Archipelago connection always wins: with one,
 * this mod does nothing. */
#ifndef TOR_STANDALONE_TEST
#include "tomba_archipelago_client.h"
#include "tomba_archipelago_game.h"
#include "tomba_archipelago_json.h"

#include "tombi_ap_shim.h"
#include <chrono>
#endif

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <mutex>
#include <random>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

#include "tomba_offline_rando_data.inc"

#ifndef TOR_STANDALONE_TEST
extern "C" const char* tomba_ap_world_version(void);   // tomba_archipelago_game.cpp
extern "C" void tomba_ap_client_start(void);            // tomba_archipelago.cpp
extern "C" void tomba_ap_client_vblank_if_off(void);    // tomba_archipelago.cpp
#endif

namespace {
using namespace tor;

constexpr const char* kPackage = "tomba.solo-randomizer";

/* Writes a log line. */
void log(const std::string& line) {
    std::fprintf(stdout, "solo randomizer: %s\n", line.c_str());
    std::fflush(stdout);
}

// ---- a random number generator that gives the same numbers on every
// platform (std:: distributions and std::shuffle may not) ----

struct Rng {
    uint64_t s;
    /* Starts the random generator from a seed. */
    explicit Rng(uint64_t seed) : s(seed * 0x9E3779B97F4A7C15ull + 0x632BE59BD9B4E019ull) {}
    uint64_t next() {   // splitmix64
        uint64_t z = (s += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }
    // 0 .. n-1
    uint32_t below(uint32_t n) { return n ? (uint32_t)(next() % n) : 0; }
    /* Shuffles a list. */
    template <class T> void shuffle(std::vector<T>& v) {
        for (size_t i = v.size(); i > 1; --i) std::swap(v[i - 1], v[below((uint32_t)i)]);
    }
};

// ---- the logic ----

constexpr size_t kSymbolCount = sizeof kSymbols / sizeof *kSymbols;
constexpr size_t kRegionCount = sizeof kRegions / sizeof *kRegions;
constexpr size_t kNameCount = sizeof kLocationNames / sizeof *kLocationNames;

struct Logic {
    const Config& cfg;
    std::vector<int> row_by_name;           // location name -> row of cfg.locs, -1 none
    std::vector<int> counts;                // symbol -> held
    std::vector<uint8_t> region;            // reachable regions
    std::vector<uint8_t> reached;           // reachable rows
    std::vector<uint8_t> collected;         // rows whose item is in counts

    /* Prepares the rules for a configuration. */
    explicit Logic(const Config& c) : cfg(c), row_by_name(kNameCount, -1) {
        for (int i = 0; i < cfg.nlocs; ++i) row_by_name[cfg.locs[i].name] = i;
    }

    /* Tells whether a rule is met with the items collected so far. */
    bool eval(uint16_t n) const {
        const Node& r = kNodes[n];
        switch (r.op) {
        case 0: return true;
        case 1: return counts[r.a] >= (int)r.b;
        case 2: { int row = row_by_name[r.a]; return row >= 0 && reached[row]; }
        case 3: return region[r.a] != 0;
        case 4:
            for (uint16_t i = 0; i < r.b; ++i)
                if (!eval(kChildren[r.a + i])) return false;
            return true;
        case 5:
            for (uint16_t i = 0; i < r.b; ++i)
                if (eval(kChildren[r.a + i])) return true;
            return false;
        }
        return false;
    }

    // Everything reachable from `base` (symbol counts), collecting the item of
    // each reachable row in `placed` (symbol, -1 empty) as Archipelago's
    // sweep does.
    void sweep(const std::vector<int>& base, const std::vector<int>& placed) {
        counts = base;
        region.assign(kRegionCount, 0);
        reached.assign(cfg.nlocs, 0);
        collected.assign(cfg.nlocs, 0);
        region[kMenuRegion] = 1;
        for (bool changed = true; changed;) {
            changed = false;
            for (int i = 0; i < cfg.nexits; ++i) {
                const ExitRow& e = cfg.exits[i];
                if (region[e.from] && !region[e.to] && eval(e.rule)) {
                    region[e.to] = 1;
                    changed = true;
                }
            }
            for (int i = 0; i < cfg.nlocs; ++i) {
                const LocRow& l = cfg.locs[i];
                if (!reached[i] && region[l.region] && eval(l.rule)) {
                    reached[i] = 1;
                    changed = true;
                }
                if (reached[i] && !collected[i] && placed[i] >= 0) {
                    collected[i] = 1;
                    counts[placed[i]]++;
                    changed = true;
                }
            }
        }
    }
};

struct Seed {
    uint32_t seed = 0;
    uint8_t config = 0;
    uint16_t run = 0;
    std::vector<int> placed;                        // row -> symbol
    std::unordered_map<int64_t, int> item_at;       // location ap id -> item ap id
    std::vector<int64_t> start;                     // starting items, ap ids
    bool ok = false;
};

// One fill attempt (Archipelago's assumed fill): progression first, each item
// to a random location still reachable without it and the items left to
// place; then the excluded locations get junk; then the rest at random.
bool fill_once(const Config& cfg, Rng& rng, std::vector<int>& placed) {
    std::vector<int> start(kSymbolCount, 0);
    for (int i = 0; i < cfg.nstart; ++i) start[cfg.start[i]]++;

    placed.assign(cfg.nlocs, -1);
    std::vector<int> empty;
    for (int i = 0; i < cfg.nlocs; ++i) {
        if (cfg.locs[i].locked >= 0) placed[i] = cfg.locs[i].locked;
        else if (cfg.locs[i].ap_id) empty.push_back(i);
    }

    std::vector<int> prog, useful, junk;
    for (int i = 0; i < cfg.npool; ++i) {
        const PoolRow& p = cfg.pool[i];
        auto& list = p.cls == 0 ? prog : p.cls == 1 ? useful : junk;
        for (int k = 0; k < p.count; ++k) list.push_back(p.symbol);
    }
    uint32_t total_weight = 0;
    for (int i = 0; i < cfg.nweights; ++i) total_weight += cfg.weights[i].weight;
    for (int k = 0; k < cfg.fillers; ++k) {
        uint32_t pick = rng.below(total_weight);
        for (int i = 0; i < cfg.nweights; ++i) {
            if (pick < cfg.weights[i].weight) { junk.push_back(cfg.weights[i].symbol); break; }
            pick -= cfg.weights[i].weight;
        }
    }
    if (prog.size() + useful.size() + junk.size() != empty.size()) {
        log("item pool (" + std::to_string(prog.size() + useful.size() + junk.size()) +
            ") does not match the locations (" + std::to_string(empty.size()) + ")");
        return false;
    }

    Logic logic(cfg);
    rng.shuffle(prog);
    std::vector<uint8_t> filled(cfg.nlocs, 0);
    while (!prog.empty()) {
        int item = prog.back();
        prog.pop_back();
        std::vector<int> base = start;
        for (int s : prog) base[s]++;
        logic.sweep(base, placed);
        std::vector<int> spots;
        for (int row : empty)
            if (!filled[row] && logic.reached[row] && !cfg.locs[row].excluded) spots.push_back(row);
        if (spots.empty()) return false;
        int row = spots[rng.below((uint32_t)spots.size())];
        placed[row] = item;
        filled[row] = 1;
    }

    std::vector<int> rest;
    for (int row : empty)
        if (!filled[row]) rest.push_back(row);
    rng.shuffle(rest);
    rng.shuffle(junk);
    // excluded locations first, junk only
    std::stable_partition(rest.begin(), rest.end(), [&](int row) { return cfg.locs[row].excluded != 0; });
    std::vector<int> others = useful;
    size_t j = 0;
    for (int row : rest) {
        if (!cfg.locs[row].excluded) break;
        if (j >= junk.size()) return false;
        placed[row] = junk[j++];
        filled[row] = 1;
    }
    others.insert(others.end(), junk.begin() + (ptrdiff_t)j, junk.end());
    rng.shuffle(others);
    size_t o = 0;
    for (int row : rest) {
        if (filled[row]) continue;
        placed[row] = others[o++];
        filled[row] = 1;
    }

    // Beatable, and every location reachable (accessibility: full)
    logic.sweep(start, placed);
    for (int i = 0; i < cfg.nlocs; ++i)
        if (!logic.reached[i]) return false;
    return logic.eval(cfg.goal);
}

/* Creates a seed: places every item so that the game can be finished. */
Seed generate(uint32_t seed, uint8_t config, uint16_t run) {
    Seed out;
    out.seed = seed;
    out.config = config;
    out.run = run;
    const Config& cfg = kConfigs[config & (sizeof kConfigs / sizeof *kConfigs - 1)];
    Rng rng(((uint64_t)seed << 8) | config);
    for (int attempt = 0; attempt < 200; ++attempt) {
        if (fill_once(cfg, rng, out.placed)) {
            out.ok = true;
            if (attempt) log("seed filled at attempt " + std::to_string(attempt + 1));
            break;
        }
    }
    if (!out.ok) {
        log("could not fill seed " + std::to_string(seed));
        return out;
    }
    for (int i = 0; i < cfg.nlocs; ++i) {
        const LocRow& l = cfg.locs[i];
        if (l.ap_id && out.placed[i] >= 0 && out.placed[i] < kRealItems)
            out.item_at[l.ap_id] = kItems[out.placed[i]].ap_id;
    }
    for (int i = 0; i < cfg.nstart; ++i)
        if (cfg.start[i] < kRealItems) out.start.push_back(kItems[cfg.start[i]].ap_id);
    return out;
}

// A location as the spoiler names it: item locations carry their region in
// their name already ("Mailbox (Village Of All Beginnings)"), events do not
std::string where(const LocRow& l) {
    std::string name = kLocationNames[l.name];
    std::string region = std::string("(") + kRegions[l.region] + ")";
    if (name.size() >= region.size() && name.compare(name.size() - region.size(), region.size(), region) == 0)
        return name;
    return name + " " + region;
}

// ---- the playthrough (Archipelago's spoiler "Playthrough") ----

// Spheres of the item rows needed to win: sphere 1 is what can be reached
// from the start, sphere 2 what those items open up, and so on. Only the
// progression items the goal needs are listed: Archipelago's pruning (take
// each away, last sphere first; if the game can still be won without it, it
// was not needed). Logic events (Started/Cleared) come by themselves.
std::vector<std::vector<int>> playthrough(const Config& cfg, const std::vector<int>& placed) {
    std::vector<int> start(kSymbolCount, 0);
    for (int i = 0; i < cfg.nstart; ++i) start[cfg.start[i]]++;
    Logic logic(cfg);

    // Rows whose items count: logic events always, item rows when `use` says so
    auto masked = [&](const std::vector<uint8_t>& use) {
        std::vector<int> out(cfg.nlocs, -1);
        for (int i = 0; i < cfg.nlocs; ++i)
            if (placed[i] >= 0 && (!cfg.locs[i].ap_id || use[i])) out[i] = placed[i];
        return out;
    };
    auto spheres_of = [&](const std::vector<uint8_t>& use, bool all_items) {
        std::vector<std::vector<int>> spheres;
        std::vector<uint8_t> have(cfg.nlocs, 0);
        for (;;) {
            logic.sweep(start, masked(have));
            std::vector<int> sphere;
            bool more = false;
            for (int i = 0; i < cfg.nlocs; ++i) {
                if (have[i] || !cfg.locs[i].ap_id || !logic.reached[i] || placed[i] < 0) continue;
                if (!use[i] && !all_items) continue;
                have[i] = 1;
                more = true;
                if (use[i]) sphere.push_back(i);
            }
            if (!more) break;
            if (!sphere.empty()) spheres.push_back(sphere);
        }
        return spheres;
    };

    // Every progression item row, in the spheres the whole seed gives
    std::vector<uint8_t> prog(cfg.nlocs, 0);
    for (int i = 0; i < cfg.nlocs; ++i)
        if (cfg.locs[i].ap_id && placed[i] >= 0 && placed[i] < kRealItems && kItems[placed[i]].cls == 0)
            prog[i] = 1;
    std::vector<std::vector<int>> full = spheres_of(prog, true);

    // Prune: last sphere first
    std::vector<uint8_t> need = prog;
    for (auto s = full.rbegin(); s != full.rend(); ++s)
        for (auto r = s->rbegin(); r != s->rend(); ++r) {
            need[*r] = 0;
            logic.sweep(start, masked(need));
            if (!logic.eval(cfg.goal)) need[*r] = 1;
        }
    return spheres_of(need, false);
}

#ifndef TOR_STANDALONE_TEST
// ---- settings: the launcher's Solo Randomizer window ----

// The game folder: the exe's, or (Linux AppImage) the writable data folder
// AppRun runs the game from: the exe itself is inside the read-only image,
// and SDL resolves the data folder's symlink to it
std::filesystem::path exe_dir() {
    if (std::getenv("TOMBA_RECOMP_APPIMAGE_PATH")) {
        std::error_code ec;
        std::filesystem::path cwd = std::filesystem::current_path(ec);
        if (!ec) return cwd;
    }
    return tombi_data_dir();
}

/* Picks a random seed number. */
uint32_t random_seed() {
    std::random_device rd;
    return 1 + (uint32_t)((((uint64_t)rd() << 32) | rd()) % 999999999ull);
}

// What the window set: the options, and the seed it generated (0: none yet,
// a new game then gets a random seed with these options). Launcher thread and
// emulation thread: under g_settings_lock.
struct Settings {
    uint8_t config = 1 | 2;        // open world, start with Baron
    uint32_t seed = 0;             // generated seed
    uint8_t seed_config = 0;       // the options it was generated with
};
std::mutex g_settings_lock;
Settings g_settings;
bool g_settings_loaded = false;

/* Path of the settings file. */
std::filesystem::path settings_path() { return exe_dir() / "solo_randomizer.ini"; }

/* Reads the settings file, once. */
void load_settings() {
    std::lock_guard<std::mutex> lock{ g_settings_lock };
    if (g_settings_loaded) return;
    g_settings_loaded = true;
    std::ifstream in(settings_path());
    std::string line;
    while (std::getline(in, line)) {
        size_t eq = line.find('=');
        if (eq == std::string::npos || line[0] == '#') continue;
        std::string key = line.substr(0, eq);
        long long v = std::atoll(line.c_str() + eq + 1);
        if (key == "options") g_settings.config = (uint8_t)(v & 7);
        else if (key == "seed" && v >= 0 && v <= 999999999) g_settings.seed = (uint32_t)v;
        else if (key == "seed_options") g_settings.seed_config = (uint8_t)(v & 7);
    }
}

/* Writes the settings file. */
void save_settings() {
    Settings s;
    {
        std::lock_guard<std::mutex> lock{ g_settings_lock };
        s = g_settings;
    }
    std::ofstream out(settings_path(), std::ios::trunc);
    out << "# Solo Randomizer, written by the launcher's Solo Randomizer window.\n";
    out << "# options: 1 open world, 2 start with Baron, 4 start with Funky Parasol\n";
    out << "options=" << (int)s.config << "\n";
    out << "seed=" << s.seed << "\n";
    out << "seed_options=" << (int)s.seed_config << "\n";
}

// The seed and options a new game plays
void new_game_seed(uint32_t& seed, uint8_t& config) {
    load_settings();
    std::lock_guard<std::mutex> lock{ g_settings_lock };
    if (g_settings.seed) {
        seed = g_settings.seed;
        config = g_settings.seed_config;
    } else {
        seed = random_seed();
        config = g_settings.config;
    }
}

// ---- files ----

// The checks made in each playthrough
std::filesystem::path folder() {
    return exe_dir() / "saves" / "solo_randomizer";
}

// The newest seed's spoiler log, in the game folder (user, 2026-12-23)
std::filesystem::path spoiler_folder() {
    return exe_dir() / "Spoiler Log";
}

/* File name of a seed and its configuration. */
std::string seed_stem(uint32_t seed, uint8_t config) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "seed%09u-options%u", seed, config);
    return buf;
}

/* File name of one game of a seed. */
std::string stem(const Seed& s) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "-run%05u", s.run);
    return seed_stem(s.seed, s.config) + buf;
}

/* Path of a seed's spoiler file. */
std::filesystem::path spoiler_path(uint32_t seed, uint8_t config) {
    return spoiler_folder() / (seed_stem(seed, config) + "-spoiler.txt");
}

/* Tells whether a file is a spoiler. */
bool is_spoiler(const std::filesystem::path& p) {
    const std::string name = p.filename().string();
    return name.size() >= 12 && name.compare(name.size() - 12, 12, "-spoiler.txt") == 0;
}

/* Reads which locations were already checked. */
std::vector<int64_t> read_checks(const Seed& s) {
    std::vector<int64_t> out;
    std::ifstream in(folder() / (stem(s) + ".checks"));
    long long id;
    while (in >> id) out.push_back(id);
    return out;
}

/* Notes a checked location in the file. */
void append_check(const Seed& s, int64_t id) {
    std::error_code ec;
    std::filesystem::create_directories(folder(), ec);
    std::ofstream out(folder() / (stem(s) + ".checks"), std::ios::app);
    out << id << "\n";
}

// The newest seed's spoiler log: the only one in the folder.
std::filesystem::path latest_spoiler() {
    std::error_code ec;
    std::filesystem::path best;
    std::filesystem::file_time_type best_time{};
    for (const auto& e : std::filesystem::directory_iterator(spoiler_folder(), ec)) {
        if (!is_spoiler(e.path())) continue;
        auto t = e.last_write_time(ec);
        if (best.empty() || t > best_time) { best = e.path(); best_time = t; }
    }
    return best;
}

// A new seed's spoiler log. Only the newest seed keeps one: the others in the
// folder are deleted (user, 2026-12-23). The checks files stay.
void write_spoiler(const Seed& s) {
    std::error_code ec;
    std::filesystem::create_directories(spoiler_folder(), ec);
    const std::filesystem::path path = spoiler_path(s.seed, s.config);
    std::vector<std::filesystem::path> old;
    for (const auto& e : std::filesystem::directory_iterator(spoiler_folder(), ec))
        if (is_spoiler(e.path()) && e.path().filename() != path.filename()) old.push_back(e.path());
    for (const auto& o : old) std::filesystem::remove(o, ec);
    if (std::filesystem::exists(path, ec)) return;
    const Config& cfg = kConfigs[s.config];
    std::ofstream out(path);
    out << "Tomba! Solo Randomizer\nSeed: " << s.seed << "\n";
    for (size_t i = 0; i < sizeof kConfigOptions / sizeof *kConfigOptions; ++i)
        out << kConfigOptions[i] << ": " << ((s.config >> i) & 1 ? "on" : "off") << "\n";
    out << "\nStarting items:\n";
    for (int i = 0; i < cfg.nstart; ++i) out << "  " << kSymbols[cfg.start[i]] << "\n";

    // Playthrough, numbered in steps like Archipelago's spoiler: step 0 is
    // what Tomba starts with, then each step is what the steps before it
    // open up (user, 2026-12-23)
    std::vector<std::vector<int>> spheres = playthrough(cfg, s.placed);
    out << "\nPlaythrough:\n"
           "(only the items needed to win, in the order you can find them: everything in a\n"
           " step can be reached with the items of the steps before it)\n";
    out << "\n0: {\n";
    for (int i = 0; i < cfg.nstart; ++i)
        if (cfg.start[i] < kRealItems && kItems[cfg.start[i]].cls == 0)
            out << "  Start: " << kSymbols[cfg.start[i]] << "\n";
    out << "}\n";
    for (size_t n = 0; n < spheres.size(); ++n) {
        out << "\n" << (n + 1) << ": {\n";
        for (int row : spheres[n]) {
            const LocRow& l = cfg.locs[row];
            out << "  " << where(l) << ": " << kSymbols[s.placed[row]] << "\n";
        }
        out << "}\n";
    }
    out << "\n" << (spheres.size() + 1) << ": {\n  A Real Evil Pig (Goal)\n}\n";

    out << "\nLocations (by region):\n";
    std::vector<int> rows;
    for (int i = 0; i < cfg.nlocs; ++i)
        if (cfg.locs[i].ap_id && s.placed[i] >= 0) rows.push_back(i);
    std::stable_sort(rows.begin(), rows.end(), [&](int a, int b) {
        return std::strcmp(kRegions[cfg.locs[a].region], kRegions[cfg.locs[b].region]) < 0;
    });
    uint16_t last = 0xFFFF;
    for (int row : rows) {
        const LocRow& l = cfg.locs[row];
        if (l.region != last) { out << "\n" << kRegions[l.region] << "\n"; last = l.region; }
        out << "  " << kLocationNames[l.name] << ": " << kSymbols[s.placed[row]] << "\n";
    }
}

// ---- the save's marker ----

constexpr uint32_t MARKER = 0x8009C4F4u;     // inventory amounts of ids 0xE8..0xEF
constexpr uint8_t MARKER_MAGIC = 0xA5;
constexpr uint32_t GAME_STATE_1 = 0x801FD848u;
constexpr uint32_t GUIDE_VAR = 0x8009C212u;   // 0 until the guide's first talk: a new game

struct Marker { bool valid; uint8_t config; uint32_t seed; uint16_t run; };

/* Reads the mark of the seed from the game's memory. */
Marker read_marker() {
    uint8_t b[8];
    for (int i = 0; i < 8; ++i) b[i] = psx_mod_read_byte(MARKER + i);
    Marker m;
    m.valid = b[0] == MARKER_MAGIC && b[1] < sizeof kConfigs / sizeof *kConfigs;
    m.config = b[1];
    m.seed = (uint32_t)b[2] | (uint32_t)b[3] << 8 | (uint32_t)b[4] << 16 | (uint32_t)b[5] << 24;
    m.run = (uint16_t)(b[6] | b[7] << 8);
    if (m.seed == 0 || m.seed > 999999999) m.valid = false;
    return m;
}

/* Writes the mark of the seed in the game's memory, so that it is saved with it. */
void write_marker(const Seed& s) {
    uint8_t b[8] = { MARKER_MAGIC, s.config,
                     (uint8_t)s.seed, (uint8_t)(s.seed >> 8), (uint8_t)(s.seed >> 16), (uint8_t)(s.seed >> 24),
                     (uint8_t)s.run, (uint8_t)(s.run >> 8) };
    for (int i = 0; i < 8; ++i) psx_mod_write_byte(MARKER + i, b[i]);
}

// ---- the offline server ----

std::atomic<bool> g_enabled{ false };
std::atomic<bool> g_playing{ false };   // a seed is live: Authenticated
bool g_installed = false;               // emulation thread
bool g_gave_way = false;                // a real room was there first
Seed g_seed;                            // emulation thread
std::set<int64_t> g_checked;            // emulation thread (send_locations runs there too)
uint32_t g_next_index = 0;
bool g_through_title = true;            // seen the title since the last decision
int g_in_game_frames = 0;
unsigned g_frame = 0;

/* Local server: state of the connection. */
tombaap::Status server_status() {
    return g_playing ? tombaap::Status::Authenticated : tombaap::Status::Idle;
}

/* Local server: sends an item to the game side. */
void push_item(int64_t item, bool notify) {
    tombaap::Event e;
    e.type = tombaap::EventType::ItemReceived;
    e.id = item;
    e.index = g_next_index++;
    e.notify = notify;
    tombaap::offline_push_event(e);
}

/* Local server: tells the game side that a location is checked. */
void push_checked(int64_t location) {
    tombaap::Event e;
    e.type = tombaap::EventType::LocationChecked;
    e.id = location;
    tombaap::offline_push_event(e);
}

/* Local server: receives the checked locations and gives their items. */
void server_send_locations(const std::vector<int64_t>& ids) {
    if (!g_playing) return;
    for (int64_t id : ids) {
        if (!g_checked.insert(id).second) continue;
        auto it = g_seed.item_at.find(id);
        if (it == g_seed.item_at.end()) continue;   // not a location of this seed
        append_check(g_seed, id);
        push_checked(id);
        // Sent by ourselves: the game side then says "Found X", not "Received X"
        tombaap::Message msg;
        msg.item_recv = true;
        msg.has_index = true;
        msg.index = g_next_index;
        msg.sender = "Tomba";
        for (const ItemRow& r : kItems)
            if (r.ap_id == it->second) { msg.item = r.name; break; }
        msg.text = "Solo Randomizer: found " + msg.item;
        tombaap::offline_push_message(msg);
        push_item(it->second, false);
    }
}

/* Local server: the game was finished. */
void server_send_goal() {
    log("goal complete: seed " + std::to_string(g_seed.seed) + " finished!");
}

const tombaap::OfflineServer kServer = { server_status, server_send_locations, server_send_goal, "Tomba" };

/* Local server: sends a setting of the seed. */
void push_slot(const char* key, const std::string& json) {
    tombaap::Event e;
    e.type = tombaap::EventType::SlotData;
    e.key = key;
    e.value = json;
    tombaap::offline_push_event(e);
}

/* Writes a list of numbers as JSON. */
std::string json_list(const uint8_t* v, int n) {
    std::string s = "[";
    for (int i = 0; i < n; ++i) s += (i ? "," : "") + std::to_string(v[i]);
    return s + "]";
}

// Hands the game side everything a server would on connecting.
void start_session() {
    const Config& cfg = kConfigs[g_seed.config];
    tomba_ap_game::reset_session();
    tombaap::set_offline(&kServer);   // clears the queues
    g_next_index = 0;
    g_checked.clear();

    int shared_sprites = 1;
    for (const SharedOption& o : kSharedOptions) {
        push_slot(o.name, std::to_string(o.value));
        if (!std::strcmp(o.name, "archipelago_sprites")) shared_sprites = o.value;
    }
    push_slot("open_world", (g_seed.config & 1) ? "1" : "0");
    push_slot("start_with_baron", (g_seed.config & 2) ? "1" : "0");
    push_slot("start_with_parasol", (g_seed.config & 4) ? "1" : "0");
    // open world: the 100 Year Old Man never wants Chicks (his hut and chimney
    // stay open), whatever the recorded table says
    push_slot("chicks_required", std::to_string((g_seed.config & 1) ? 0 : cfg.chicks_required));
    push_slot("deathlink", "0");
    push_slot("emulator", "0");
    push_slot("entrance_randomization", "0");
    push_slot("entrance_pairings", "{}");
    push_slot("open_world_cleared_events", json_list(cfg.cleared_events, cfg.ncleared));
    push_slot("open_world_started_events", json_list(cfg.started_events, cfg.nstarted));
    push_slot("open_world_pants", std::to_string(cfg.pants));
    push_slot("open_world_abilities", std::to_string(cfg.abilities));
    push_slot("open_world_purified", std::to_string(cfg.purified));
    if (shared_sprites) {
        // [location id, sprite (the placed item's game id), vanilla item's game id]
        std::string rows = "[";
        bool first = true;
        for (const LocFact& f : kLocFacts) {
            if (!f.has_at) continue;
            auto it = g_seed.item_at.find(f.ap_id);
            if (it == g_seed.item_at.end()) continue;
            int game_id = 0x100;
            for (const ItemRow& r : kItems)
                if (r.ap_id == it->second) { game_id = r.game_id; break; }
            rows += (first ? "" : ",") + std::string("[") + std::to_string(f.ap_id) + "," +
                    std::to_string(game_id) + "," + std::to_string(f.vanilla) + "]";
            first = false;
        }
        push_slot("item_sprites", rows + "]");
    }
    // last: the game side starts once it has the world version
    push_slot("world_version", tombaap::json::quote(tomba_ap_world_version()));

    tombaap::Event reset;
    reset.type = tombaap::EventType::ResetItems;
    tombaap::offline_push_event(reset);
    for (int64_t item : g_seed.start) push_item(item, false);
    for (int64_t id : read_checks(g_seed)) {
        if (!g_checked.insert(id).second) continue;
        auto it = g_seed.item_at.find(id);
        if (it == g_seed.item_at.end()) continue;
        push_checked(id);
        push_item(it->second, false);
    }
    g_playing = true;
    log("playing seed " + std::to_string(g_seed.seed) + " (options " + std::to_string(g_seed.config) +
        ", " + std::to_string(g_checked.size()) + " checks so far)");
}

/* Starts or continues a game of a seed. */
void play(uint32_t seed, uint8_t config, uint16_t run) {
    if (g_playing && g_seed.seed == seed && g_seed.config == config && g_seed.run == run) return;
    g_playing = false;
    Seed s = generate(seed, config, run);
    if (!s.ok) return;
    g_seed = std::move(s);
    start_session();
}

/* Leaves the current seed. */
void stop() {
    if (!g_playing) return;
    g_playing = false;
    tomba_ap_game::reset_session();
    log("this save has no Solo Randomizer seed: randomizer off for it");
}

// Open world's Fog gate (the village wind wall) is cleared by the new-game
// routine itself (the Archipelago client's clear_the_fog patch): cleared any
// later, the first room has already fenced the camera at the wall until the
// next room load. The session only starts once the new game runs, so the
// patch is put in from the title whenever the next new game is open world,
// and taken out again otherwise (it only runs as a new game is made).
constexpr uint32_t FOG_PATCH = 0x80017ABCu;
constexpr uint32_t kFogPatch[3] = { 0x340200FFu, 0xA022C10Eu, 0xA025C42Cu };
uint32_t g_fog_original[3] = {};
bool g_fog_known = false;

/* Kept from the recomp; the port does not need it. */
void capture_fog_original() {
    return;   // tombi: the new-game hook, see set_fog_patch
    uint32_t w[3];
    for (int i = 0; i < 3; ++i) w[i] = psx_mod_read_word(FOG_PATCH + 4 * i);
    if (std::equal(w, w + 3, kFogPatch)) return;   // already patched: nothing to go back to
    std::copy(w, w + 3, g_fog_original);
    g_fog_known = true;
}

/* Turns the clear fog change on or off. */
void set_fog_patch(bool on) {
    tombi_host_fog(on);
    return;
    if (!on && !g_fog_known) return;
    const uint32_t* want = on ? kFogPatch : g_fog_original;
    for (int i = 0; i < 3; ++i)
        if (psx_mod_read_word(FOG_PATCH + 4 * i) != want[i]) psx_mod_write_code_word(FOG_PATCH + 4 * i, want[i]);
}

// The options the next new game plays (new_game_seed's choice, without the random seed)
uint8_t next_new_game_config() {
    std::lock_guard<std::mutex> lock{ g_settings_lock };
    return g_settings.seed ? g_settings.seed_config : g_settings.config;
}

void offline_decide(void);

/* Once per frame: runs the randomizer when it is on. */
void offline_vblank(void) {
    offline_decide();
    // The client that plays the seed runs from the Archipelago mod's plugin;
    // with that mod off (players switch it off for solo play), from here
    if (g_enabled && !g_gave_way) tomba_ap_client_vblank_if_off();
}

/* Decides, once a game starts, whether to play a seed or leave the game as it is. */
void offline_decide(void) {
    if (!g_enabled || g_gave_way || !psx_mod_game_started()) return;
    if (!g_installed) {
        if (tombaap::status() != tombaap::Status::Idle) {
            g_gave_way = true;
            log("an Archipelago connection is running: the Solo Randomizer stays off");
            return;
        }
        tombaap::set_offline(&kServer);
        capture_fog_original();
        g_installed = true;
    }
    if (!tombaap::offline_active()) {   // a real room took over
        g_gave_way = true;
        g_playing = false;
        return;
    }

    uint8_t s1 = psx_mod_read_byte(GAME_STATE_1);
    if (s1 != 0x01) {   // title, options
        g_through_title = true;
        g_in_game_frames = 0;
        // the window may change the next seed's options: read them again twice a second
        if (++g_frame % 30 == 0) {
            load_settings();
            set_fog_patch((next_new_game_config() & 1) != 0);
        }
        return;
    }
    // In a game: decide once it has settled, then look again twice a second
    // (a save state can bring in another save)
    if (++g_in_game_frames < 30) return;
    if (!g_through_title && ++g_frame % 30 != 0) return;

    bool new_game = psx_mod_read_byte(GUIDE_VAR) == 0;
    Marker m = read_marker();
    // the game may clear the inventory table as a new game sets up: the
    // save must still say which seed it plays
    if (g_playing && new_game && !g_through_title && !m.valid) { write_marker(g_seed); return; }
    if (new_game && g_through_title) {
        Seed s;
        new_game_seed(s.seed, s.config);
        s.run = (uint16_t)(1 + std::random_device{}() % 65535);
        write_marker(s);
        g_through_title = false;
        play(s.seed, s.config, s.run);
        // a new game's seed: its spoiler log replaces the last one (already
        // there when the window generated this seed)
        if (g_playing) {
            uint64_t t0 = tombi_ticks_ms();
            write_spoiler(g_seed);
            log("spoiler log written (" + std::to_string(tombi_ticks_ms() - t0) + " ms)");
        }
        return;
    }
    g_through_title = false;
    if (m.valid) play(m.seed, m.config, m.run);
    else if (!new_game) stop();
}

/* Turns the randomizer on. */
void offline_activate(void) {
    g_enabled = true;
    tomba_ap_client_start();   // the client plays the seed: it starts with us too
}

}   // namespace

/* tombi_ap.cpp: the Solo Randomizer's start and vblank */
void tombi_solo_activate(void) { offline_activate(); }
/* Once per frame, called by the port. */
void tombi_solo_vblank(void) { offline_vblank(); }

#endif   // TOR_STANDALONE_TEST

#ifdef TOR_STANDALONE_TEST
}   // namespace

/* Test program: creates seeds or plays one without the game. */
int main(int argc, char** argv) {
    if (argc > 3 && !std::strcmp(argv[1], "play")) {   // filltest play <seed> <options>
        unsigned seed = (unsigned)std::atoi(argv[2]), c = (unsigned)std::atoi(argv[3]);
        Seed out = generate(seed, (uint8_t)c, 1);
        const Config& cfg = kConfigs[c];
        auto spheres = playthrough(cfg, out.placed);
        size_t total = 0;
        for (size_t n = 0; n < spheres.size(); ++n) {
            std::printf("%zu: {\n", n + 1);
            for (int row : spheres[n])
                std::printf("  %s: %s\n", where(cfg.locs[row]).c_str(), kSymbols[out.placed[row]]);
            std::printf("}\n");
            total += spheres[n].size();
        }
        // check: with only these items (and the start), the goal is reachable,
        // and each step's locations are reachable with the steps before it
        Logic logic(cfg);
        std::vector<int> base(kSymbolCount, 0);
        for (int i = 0; i < cfg.nstart; ++i) base[cfg.start[i]]++;
        std::vector<int> only(cfg.nlocs, -1);
        for (int i = 0; i < cfg.nlocs; ++i) if (!cfg.locs[i].ap_id) only[i] = out.placed[i];
        bool order_ok = true;
        for (auto& sphere : spheres) {
            logic.sweep(base, only);
            for (int row : sphere) if (!logic.reached[row]) order_ok = false;
            for (int row : sphere) only[row] = out.placed[row];
        }
        logic.sweep(base, only);
        std::printf("%zu steps, %zu items; order %s, goal %s\n", spheres.size(), total,
                    order_ok ? "ok" : "BROKEN", logic.eval(cfg.goal) ? "reachable" : "NOT reachable");
        return 0;
    }
    unsigned seeds = argc > 1 ? (unsigned)std::atoi(argv[1]) : 50;
    int failed = 0;
    for (unsigned c = 0; c < sizeof kConfigs / sizeof *kConfigs; ++c)
        for (unsigned s = 1; s <= seeds; ++s) {
            Seed out = generate(s, (uint8_t)c, 1);
            if (!out.ok) { ++failed; std::printf("FAIL config %u seed %u\n", c, s); }
            else if (s == 1) std::printf("config %u: %zu item locations, %zu start items\n", c, out.item_at.size(), out.start.size());
        }
    std::printf("%d failures\n", failed);
    return failed != 0;
}
#else
/* For tests: fills `seed` with `config` and prints a summary line (debug use). */
extern "C" int tomba_offline_rando_selftest(unsigned seed, unsigned config) {
    Seed s = generate(seed, (uint8_t)config, 1);
    log("selftest seed " + std::to_string(seed) + " config " + std::to_string(config) + ": " +
        (s.ok ? "ok, " + std::to_string(s.item_at.size()) + " locations" : "FAILED"));
    return s.ok ? 1 : 0;
}
#endif
