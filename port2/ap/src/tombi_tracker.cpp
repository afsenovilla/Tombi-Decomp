// tombi_tracker.cpp -- the Check Tracker's logic for the native port (from the Tomba! Recomp edition's
// tomba_event_helper.cpp). Every event and every item location (chests; pickups, 1Ups and rewards as "items"),
// grouped by area, coloured by progress:
//   not found yet / not reachable yet, found or reachable but something is missing, can be done now, done.
// The logic is the apworld's (tomba_event_helper_data.inc, written by the recomp's tools/archipelago/
// gen_event_helper.py) evaluated against the game's own memory: event flags, inventory, AP money, and the regions
// reachable through the doors (with the entrance randomizer, where the connected seed says they lead).
// A location is done when the connected slot has it checked, or (no slot) when the game's own collected flag is set.
//
// The game (runtime/fuzzy_tracker.c) draws it: it asks for the list and for the details of one row (tracker_list /
// tracker_details) a few times a second, on the game thread, as the vblank does.
#include "tombi_ap.h"
#include "tombi_ap_shim.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cctype>
#include <cstring>
#include <string>
#include <vector>

#include "tomba_event_helper_data.inc"

extern "C" uint8_t psx_mod_read_byte(uint32_t a);
extern "C" uint32_t psx_mod_read_word(uint32_t a);
extern "C" int psx_mod_game_started(void);
extern "C" int tomba_ap_door_pairings(uint8_t* out, int cap);
extern "C" int tomba_ap_forced_events(uint8_t* out, int cap);
extern "C" int tomba_ap_bunk_flowers_required(void);
extern "C" int tomba_ap_chicks_required(void);
extern "C" int tomba_ap_checked_locations(uint8_t* bits, int nbits);
extern "C" int tomba_ap_bonus_chests_randomized(void);
extern "C" int tomba_ap_butterflies_randomized(void);
extern "C" int tomba_ap_butterflies_required(void);
unsigned char* tombi_read_file(const char* path, unsigned* size);   // tombi_ap.cpp (the host's disc reader)
void tombi_free_file(void* p);

namespace {
using namespace teh;

constexpr uint32_t EVENT_FLAGS = 0x8009C10Cu;   // + id: 0 none, FF cleared, else found
constexpr uint32_t INVENTORY = 0x8009C40Cu;     // + item id: amount held
constexpr uint32_t AP_MONEY = 0x8009BCD4u;
constexpr uint32_t AREA = 0x8009BCC8u;
constexpr uint32_t SECTION = 0x8009BCCAu;

constexpr size_t kEventCount = sizeof kEvents / sizeof *kEvents;
constexpr size_t kRegionCount = sizeof kRegionNames / sizeof *kRegionNames;
constexpr size_t kAreaCount = sizeof kAreas / sizeof *kAreas;
constexpr size_t kLocationCount = sizeof kLocations / sizeof *kLocations;
constexpr size_t kEdgeCount = sizeof kEdges / sizeof *kEdges;
constexpr int kMaxLocationId = 1024;

enum Status : uint8_t { ST_UNOBTAINED, ST_OBTAINED, ST_COMPLETABLE, ST_COMPLETED };

struct GameView {
    bool started = false;
    uint8_t events[256] = {};
    uint8_t inventory[256] = {};
    uint32_t ap = 0;
    uint32_t abilities = 0;   // 8009BCEC (0x40 Animal Dash)
    uint8_t purified = 0;     // 8009C62B (0x04 Lava Caves fire out)
    uint8_t area = 0xFF;
    uint8_t section = 0xFF;
    uint8_t reach[kRegionCount] = {};
    uint8_t area_access[kListedAreas] = {};
    uint8_t status[kEventCount] = {};
    uint8_t loc_status[kLocationCount] = {};
    uint8_t loc_listed[kLocationCount] = {};
    uint8_t loc_got[kLocationCount] = {};
};
GameView g_view;
int g_view_age = 1 << 30;

constexpr uint8_t BUNK_FLOWER = 0x42;
int g_bunk_required = 5;
constexpr uint8_t CHICK = 0x00;
int g_chicks_required = 4;
constexpr uint8_t LEAF_BUTTERFLY = 0x10;
int g_butterflies_required = 29;
bool g_butterflies_randomized = true;

/* How many of an item a rule asks for. */
unsigned needed(const RuleNode& r) {
    unsigned n = r.b ? r.b : 1;
    if (r.a == BUNK_FLOWER && (unsigned)g_bunk_required < n) n = (unsigned)g_bunk_required;
    if (r.a == CHICK && (unsigned)g_chicks_required < n) n = (unsigned)g_chicks_required;
    if (r.a == LEAF_BUTTERFLY && (unsigned)g_butterflies_required < n) n = (unsigned)g_butterflies_required;
    return n;
}

/* Tells whether a rule is met with the player's items and events. */
bool eval(const GameView& v, uint16_t n) {
    const RuleNode& r = kRules[n];
    switch (r.op) {
    case OP_TRUE: return true;
    case OP_HAS: return v.inventory[r.a] >= needed(r);
    case OP_STARTED: return v.events[r.a] != 0;
    case OP_CLEARED: return v.events[r.a] == 0xFF;
    case OP_REGION: return r.a < kRegionCount && v.reach[r.a];
    case OP_AND:
        for (uint16_t i = 0; i < r.b; ++i)
            if (!eval(v, kRuleChildren[r.a + i])) return false;
        return true;
    case OP_OR:
        for (uint16_t i = 0; i < r.b; ++i)
            if (eval(v, kRuleChildren[r.a + i])) return true;
        return false;
    case OP_AP_K: return v.ap >= (uint32_t)r.a * 1000u;
    case OP_ABILITY: return (v.abilities & r.a) == r.a;
    case OP_PURIFIED: return (v.purified & r.a) == r.a;
    }
    return false;
}

uint8_t g_visited[0x20][0x20];                 // sections seen this session
std::vector<uint8_t> g_pairings;               // 5 bytes a randomized door
int g_pairings_age = 1 << 30;
uint8_t g_forced[256] = {};                    // events the client set at the start
int g_bonus_chests = -1;                       // slot's bonus_chests_randomized, -1 no slot

/* Region that a section belongs to. */
int section_region(uint8_t area, uint8_t section) {
    for (const SectionRegion& r : kSectionRegions)
        if (r.area == area && r.section == section) return r.region;
    return -1;
}

/* Region that a passage leads to, with the randomized doors applied. */
uint16_t edge_target(const Edge& e) {
    if (e.door_area == 0xFF) return e.to;
    for (size_t i = 0; i + 5 <= g_pairings.size(); i += 5) {
        const uint8_t* p = &g_pairings[i];
        if (p[0] == e.door_area && p[1] == e.door_section && p[2] == e.door_entrance) {
            int r = section_region(p[3], p[4]);
            return r >= 0 ? (uint16_t)r : e.to;
        }
    }
    return e.to;
}

// Access: reachable through the doors from the start or from anywhere Tomba has provably been (the section he is
// in, every section seen this session, every whole-section region with a cleared event), so a door whose key the
// game took back does not lock away what is behind it.
void compute(GameView& v) {
    std::fill(std::begin(v.reach), std::end(v.reach), 0);
    v.reach[kMenuRegion] = 1;
    int here = v.area < 0x20 && v.section < 0x20 ? section_region(v.area, v.section) : -1;
    if (here >= 0) v.reach[here] = 1;
    for (uint8_t a = 0; a < 0x20; ++a)
        for (uint8_t s = 0; s < 0x20; ++s)
            if (g_visited[a][s]) {
                int r = section_region(a, s);
                if (r >= 0) v.reach[r] = 1;
            }
    for (const EventRow& e : kEvents) {
        if (v.events[e.id] != 0xFF || g_forced[e.id]) continue;
        bool whole_section = false;
        for (const SectionRegion& r : kSectionRegions)
            if (r.region == e.region) { whole_section = true; break; }
        if (whole_section) v.reach[e.region] = 1;
    }
    static uint16_t targets[kEdgeCount];
    for (size_t i = 0; i < kEdgeCount; ++i) targets[i] = edge_target(kEdges[i]);
    for (bool changed = true; changed;) {
        changed = false;
        for (size_t i = 0; i < kEdgeCount; ++i) {
            const Edge& e = kEdges[i];
            if (v.reach[e.from] && !v.reach[targets[i]] && eval(v, e.rule)) {
                v.reach[targets[i]] = 1;
                changed = true;
            }
        }
    }
    std::fill(std::begin(v.area_access), std::end(v.area_access), 0);
    for (size_t r = 0; r < kRegionCount; ++r)
        if (v.reach[r] && kRegionArea[r] < kListedAreas) v.area_access[kRegionArea[r]] = 1;
    for (size_t i = 0; i < kEventCount; ++i) {
        uint8_t f = v.events[kEvents[i].id];
        v.status[i] = f == 0xFF ? ST_COMPLETED
                    : f == 0    ? ST_UNOBTAINED
                    : eval(v, kEvents[i].clear_rule) ? ST_COMPLETABLE : ST_OBTAINED;
    }
    for (size_t i = 0; i < kLocationCount; ++i) {
        const LocationRow& l = kLocations[i];
        v.loc_status[i] = v.loc_got[i]       ? ST_COMPLETED
                        : !v.reach[l.region] ? ST_UNOBTAINED
                        : eval(v, l.rule)    ? ST_COMPLETABLE : ST_OBTAINED;
    }
}

/* Reads the game's state and works out what can be reached. */
void refresh() {
    GameView& v = g_view;
    v = GameView();
    v.started = psx_mod_game_started() != 0;
    if (++g_pairings_age > 12) {
        g_pairings_age = 0;
        uint8_t buf[5 * 256];
        int n = tomba_ap_door_pairings(buf, 256);
        g_pairings.assign(buf, buf + std::max(n, 0) * 5);
        uint8_t ids[256];
        int m = tomba_ap_forced_events(ids, 256);
        std::fill(std::begin(g_forced), std::end(g_forced), 0);
        for (int i = 0; i < m; ++i) g_forced[ids[i]] = 1;
        g_bunk_required = tomba_ap_bunk_flowers_required();
        g_bonus_chests = tomba_ap_bonus_chests_randomized();
        g_chicks_required = tomba_ap_chicks_required();
        g_butterflies_required = tomba_ap_butterflies_required();
        g_butterflies_randomized = tomba_ap_butterflies_randomized() != 0;
    }
    if (!v.started) return;
    for (int i = 0; i < 256; ++i) {
        v.events[i] = psx_mod_read_byte(EVENT_FLAGS + i);
        v.inventory[i] = psx_mod_read_byte(INVENTORY + i);
    }
    v.ap = psx_mod_read_word(AP_MONEY);
    v.abilities = psx_mod_read_word(0x8009BCECu);
    v.purified = psx_mod_read_byte(0x8009C62Bu);
    v.area = psx_mod_read_byte(AREA);
    v.section = psx_mod_read_byte(SECTION);
    uint8_t checked[kMaxLocationId / 8];
    const int server = tomba_ap_checked_locations(checked, kMaxLocationId);
    for (size_t i = 0; i < kLocationCount; ++i) {
        const LocationRow& l = kLocations[i];
        v.loc_listed[i] = !(l.bonus && l.kind == 1 && g_bonus_chests == 0) &&
                          !(!g_butterflies_randomized && l.vanilla == LEAF_BUTTERFLY && !l.at &&
                            std::strncmp(l.name, "Leaf Butterfly ", 15) == 0);
        if (server >= 0)
            v.loc_got[i] = l.ap_id < kMaxLocationId && (checked[l.ap_id >> 3] >> (l.ap_id & 7) & 1);
        else
            v.loc_got[i] = l.at && (psx_mod_read_byte(l.at) & l.at_mask) != 0;
    }
    compute(v);
}

// The view is refreshed at most every few vblanks, whoever asks.
void fresh() {
    if (g_view_age >= 8) {
        refresh();
        g_view_age = 0;
    }
}

/* Area of the tracker's list that the player is in. */
uint8_t listed_area_here(const GameView& v) {
    if (v.area >= 0x20) return 0xFF;
    int r = v.section < 0x20 ? section_region(v.area, v.section) : -1;
    return r >= 0 ? kRegionArea[r] : kAreaAlias[v.area];
}

/* Name of an item. */
const char* item_name(uint16_t id) {
    for (const ItemName& n : kItemNames)
        if (n.id == id) return n.name;
    return "?";
}
/* Name of an event. */
const char* event_name(uint16_t id) {
    for (const EventRow& e : kEvents)
        if (e.id == id) return e.name;
    return "?";
}
/* Name of an area. */
const char* area_name(uint8_t id) {
    for (const AreaRow& a : kAreas)
        if (a.id == id) return a.name;
    return "Other";
}

// ---- the game's own event descriptions (the Event menu's "View"), from the player's disc: SYSTEM/DSPSUB.BIN holds
// a WFM3 font of 59 glyphs and, after it, one text record per event id (FFFA, five words, glyph codes 0x80nn, FFFD a
// line break, FFFC the end). The glyphs are numbered in order of first use (kDescGlyphs, worked out from the text).
constexpr char kDescGlyphs[] = "Find thebraclsoyKmPg.M10YOWBwkfTup?LNCEv,DIAjHSxR'VG?JUQz!-";
/* Character of a glyph of the descriptions. */
char desc_glyph(unsigned g) { return g < sizeof kDescGlyphs - 1 ? kDescGlyphs[g] : '?'; }
std::string g_desc[256];
bool g_desc_ready = false, g_desc_tried = false;

/* Reads the events' descriptions from the disc, once. */
void load_descriptions() {
    if (g_desc_tried || !psx_mod_game_started()) return;
    g_desc_tried = true;
    unsigned n = 0;
    unsigned char* d = tombi_read_file("SYSTEM/DSPSUB.BIN", &n);
    if (!d) return;
    if (n < 0x1000) { tombi_free_file(d); return; }
    auto u16 = [&](size_t at) { return (unsigned)(d[at] | (d[at + 1] << 8)); };
    size_t base = 0;
    for (size_t i = 0; i + 16 < n; ++i)
        if (d[i] == 'W' && d[i + 1] == 'F' && d[i + 2] == 'M' && d[i + 3] == '3' && u16(i + 14) == 59) { base = i; break; }
    std::vector<std::string> recs;
    for (size_t p = base ? base + 144 : n; p + 2 < n && recs.size() < 256;) {
        if (u16(p) != 0xFFFA) { ++p; continue; }
        p += 12;
        std::string t;
        while (p + 2 < n) {
            unsigned c = u16(p);
            p += 2;
            if (c == 0xFFFC || c == 0xFFFB || c == 0xFFFF) break;
            if (c == 0xFFFD) t += ' ';
            else if (c >= 0x8000) t += desc_glyph(c & 0xFF);
        }
        recs.push_back(t);
    }
    tombi_free_file(d);
    if (recs.empty() || recs[0].rfind("Find the bracelet", 0) != 0) return;   // another disc's table
    for (size_t i = 0; i < recs.size(); ++i) {
        std::string t = recs[i];
        while (!t.empty() && t.back() == ' ') t.pop_back();
        for (size_t q = t.find("  "); q != std::string::npos; q = t.find("  ")) t.erase(q, 1);
        if (t.find_first_not_of("? ") == std::string::npos) t.clear();
        g_desc[i] = t;
    }
    g_desc_ready = true;
}

/* Description of an event, or null. */
const std::string* event_description(uint8_t id) {
    if (!g_desc_ready) return nullptr;
    int r = id <= 0x41 ? id : id >= 0x49 ? id - 1 : -1;
    if (r < 0 || g_desc[r].empty()) return nullptr;
    return &g_desc[r];
}

/* Hint for how to do an event. */
const char* event_how(uint8_t id) {
    switch (id) {
    case 0x77:
        return "Go to The Pond (Ol' Pond), stand at the edge and use the Mighty Fish Food, then dive in and touch the "
               "Mighty Fish. Also works in the Haunted Mansion pool and the Masakari River.";
    default: return nullptr;
    }
}

// ---- output ----
struct Out {
    tombi_tracker_line* out;
    int cap, n;
    /* Adds a line to the tracker's list. */
    void add(uint8_t kind, uint8_t status, uint8_t indent, uint8_t area, int32_t id, const char* text) {
        if (n >= cap) return;
        tombi_tracker_line& l = out[n++];
        l.kind = kind, l.status = status, l.indent = indent, l.area = area, l.id = id;
        std::snprintf(l.text, sizeof l.text, "%s", text);
    }
};

/* Tells whether the filters show a kind of location. */
bool kind_shown(unsigned f, const LocationRow& l) { return l.kind == 1 ? (f & TT_CHESTS) : (f & TT_ITEMS); }
/* Tells whether the filters show a status. */
bool status_shown(unsigned f, uint8_t st) {
    return !((f & TT_HIDE_UNFOUND) && st == ST_UNOBTAINED) && !((f & TT_HIDE_DONE) && st == ST_COMPLETED);
}

/* Adds the lines that explain what a rule still needs. */
void rule_lines(Out& o, const GameView& v, uint16_t n, int self_event, int depth) {
    const RuleNode& r = kRules[n];
    if (r.op == OP_AND) {
        for (uint16_t i = 0; i < r.b; ++i) rule_lines(o, v, kRuleChildren[r.a + i], self_event, depth);
        return;
    }
    if (r.op == OP_STARTED && r.a == self_event) return;   // "the event is found": implied
    const bool met = eval(v, n);
    char buf[160];
    switch (r.op) {
    case OP_TRUE: std::snprintf(buf, sizeof buf, "Nothing more"); break;
    case OP_HAS:
        if (needed(r) == 0) std::snprintf(buf, sizeof buf, "No %s needed", item_name(r.a));
        else if (needed(r) > 1) std::snprintf(buf, sizeof buf, "Have %s x%u", item_name(r.a), needed(r));
        else std::snprintf(buf, sizeof buf, "Have %s", item_name(r.a));
        break;
    case OP_STARTED: std::snprintf(buf, sizeof buf, "Find \"%s\"", event_name(r.a)); break;
    case OP_CLEARED: std::snprintf(buf, sizeof buf, "Complete \"%s\"", event_name(r.a)); break;
    case OP_REGION: std::snprintf(buf, sizeof buf, "Reach %s", kRegionNames[r.a]); break;
    case OP_AP_K: std::snprintf(buf, sizeof buf, "Have %u,000 AP", r.a); break;
    case OP_ABILITY: std::snprintf(buf, sizeof buf, "%s", r.a == 0x40 ? "Can Animal Dash" : "Have the ability"); break;
    case OP_PURIFIED: std::snprintf(buf, sizeof buf, "%s", r.a == 0x04 ? "The Lava Caves fire is out" : "Purified"); break;
    case OP_OR: std::snprintf(buf, sizeof buf, "One of:"); break;
    default: buf[0] = 0; break;
    }
    o.add(TT_K_LINE, met ? TT_S_MET : TT_S_UNMET, (uint8_t)depth, 0, 0, buf);
    if (r.op == OP_OR)
        for (uint16_t i = 0; i < r.b; ++i) {
            uint16_t child = kRuleChildren[r.a + i];
            if (kRules[child].op == OP_AND) {
                o.add(TT_K_NOTE, TT_S_PLAIN, (uint8_t)(depth + 1), 0, 0, "all of:");
                for (uint16_t j = 0; j < kRules[child].b; ++j)
                    rule_lines(o, v, kRuleChildren[kRules[child].a + j], self_event, depth + 2);
            } else {
                rule_lines(o, v, child, self_event, depth + 1);
            }
        }
}

// "Region, Area" (the area left out when the region is named after it; the game's font has no brackets)
void where_text(char* buf, size_t n, uint16_t region, uint8_t area, bool there) {
    const char* r = kRegionNames[region];
    const char* a = area_name(area);
    size_t al = std::strlen(a);
    bool same = true;
    for (size_t i = 0; i < al && same; ++i) same = r[i] && std::tolower((unsigned char)r[i]) == std::tolower((unsigned char)a[i]);
    if (same) std::snprintf(buf, n, "%s%s", r, there ? "" : " - no access yet");
    else std::snprintf(buf, n, "%s, %s%s", r, a, there ? "" : " - no access yet");
}

const char* kStatusText[4] = { "Not found yet", "Found - needs something first", "Found - can be completed now",
                               "Completed" };
const char* kLocStatusText[4] = { "Can't be reached yet", "Reachable - needs something first",
                                  "Can be collected now", "Collected" };

}  // namespace

// Once a vblank (every mode): where Tomba goes is kept, so what he has been through stays open.
void tombi_tracker_vblank(void) {
    ++g_view_age;
    if (!psx_mod_game_started()) {
        std::memset(g_visited, 0, sizeof g_visited);   // title screen: a new session
        return;
    }
    const uint8_t a = psx_mod_read_byte(AREA), s = psx_mod_read_byte(SECTION);
    if (a < 0x20 && s < 0x20) g_visited[a][s] = 1;
    load_descriptions();
}

/* Area of the list that the player is in; 0xFF when none. */
int tombi_tracker_here(void) {
    fresh();
    return g_view.started ? listed_area_here(g_view) : 0xFF;
}

// Every area with something listed: its header, then its events, chests and items (as flags choose).
int tombi_tracker_list(unsigned flags, tombi_tracker_line* out, int cap, int* done_out, int* total_out) {
    fresh();
    const GameView& v = g_view;
    Out o{ out, cap, 0 };
    int all_total = 0, all_done = 0;
    if (!v.started) {
        o.add(TT_K_NOTE, TT_S_PLAIN, 0, 0xFF, -1, "Start or load a game to see its checks.");
        if (done_out) *done_out = 0;
        if (total_out) *total_out = 0;
        return o.n;
    }
    const uint8_t here = listed_area_here(v);
    for (size_t a = 0; a < kAreaCount; ++a) {
        const uint8_t area = kAreas[a].id;
        const bool current = area == here;
        if ((flags & TT_ONLY_HERE) && !current) continue;
        int total = 0, done = 0, ready = 0;
        for (size_t i = 0; i < kEventCount && (flags & TT_EVENTS); ++i)
            if (kEvents[i].area == area) {
                ++total;
                done += v.status[i] == ST_COMPLETED;
                ready += v.status[i] == ST_COMPLETABLE;
            }
        for (size_t i = 0; i < kLocationCount; ++i)
            if (kLocations[i].area == area && v.loc_listed[i] && kind_shown(flags, kLocations[i])) {
                ++total;
                done += v.loc_status[i] == ST_COMPLETED;
                ready += v.loc_status[i] == ST_COMPLETABLE;
            }
        if (total == 0) continue;
        all_total += total, all_done += done;
        const bool locked = (flags & TT_NO_ACCESS) && !current && area < kListedAreas && !v.area_access[area];
        char head[128];
        // name, then (tab) done/total and "no access": the game draws those at the right
        std::snprintf(head, sizeof head, "%s\t%s%d/%d", kAreas[a].name, locked ? "no access  " : "", done, total);
        o.add(TT_K_HEADER, current ? TT_S_HERE : locked ? TT_S_LOCKED : ready ? TT_S_AREA_READY : TT_S_AREA, 0, area,
              area, head);
        for (size_t i = 0; i < kEventCount && (flags & TT_EVENTS); ++i) {
            if (kEvents[i].area != area || !status_shown(flags, v.status[i])) continue;
            o.add(TT_K_EVENT, v.status[i], 1, area, (int32_t)i, kEvents[i].name);
        }
        for (int kind = 1; kind >= 0; --kind)
            for (size_t i = 0; i < kLocationCount; ++i) {
                const LocationRow& l = kLocations[i];
                if (l.area != area || l.kind != kind || !v.loc_listed[i] || !kind_shown(flags, l)) continue;
                if (!status_shown(flags, v.loc_status[i])) continue;
                o.add(kind == 1 ? TT_K_CHEST : TT_K_ITEM, v.loc_status[i], 1, area, 0x10000 + (int32_t)i, l.name);
            }
    }
    if (done_out) *done_out = all_done;
    if (total_out) *total_out = all_total;
    return o.n;
}

// What one row needs: where it is and each requirement, met or not.
int tombi_tracker_details(int32_t id, tombi_tracker_line* out, int cap) {
    fresh();
    const GameView& v = g_view;
    Out o{ out, cap, 0 };
    char buf[200];
    if (!v.started) return 0;
    if (id >= 0 && id < (int32_t)kEventCount) {
        const EventRow& e = kEvents[id];
        const uint8_t st = v.status[id];
        o.add(TT_K_TITLE, st, 0, e.area, id, e.name);
        o.add(TT_K_NOTE, TT_S_PLAIN, 0, e.area, id, kStatusText[st]);
        if (const std::string* desc = event_description(e.id)) o.add(TT_K_NOTE, TT_S_PLAIN, 0, e.area, id, desc->c_str());
        o.add(TT_K_HEADING, TT_S_PLAIN, 0, e.area, id, "Where");
        const bool there = v.reach[e.region] != 0;
        where_text(buf, sizeof buf, e.region, e.area, there);
        o.add(TT_K_LINE, there ? TT_S_MET : TT_S_UNMET, 0, e.area, id, buf);
        o.add(TT_K_HEADING, TT_S_PLAIN, 0, e.area, id, "To find it");
        rule_lines(o, v, e.start_rule, e.id, 0);
        o.add(TT_K_HEADING, TT_S_PLAIN, 0, e.area, id, "To complete it");
        rule_lines(o, v, e.clear_rule, e.id, 0);
        if (const char* how = event_how(e.id)) {
            o.add(TT_K_HEADING, TT_S_PLAIN, 0, e.area, id, "How");
            o.add(TT_K_NOTE, TT_S_PLAIN, 0, e.area, id, how);
        }
        return o.n;
    }
    if (id >= 0x10000 && id < 0x10000 + (int32_t)kLocationCount) {
        const int i = id - 0x10000;
        const LocationRow& l = kLocations[i];
        const uint8_t st = v.loc_status[i];
        o.add(TT_K_TITLE, st, 0, l.area, id, l.name);
        o.add(TT_K_NOTE, TT_S_PLAIN, 0, l.area, id, kLocStatusText[st]);
        o.add(TT_K_HEADING, TT_S_PLAIN, 0, l.area, id, "Where");
        const bool there = v.reach[l.region] != 0;
        where_text(buf, sizeof buf, l.region, l.area, there);
        o.add(TT_K_LINE, there ? TT_S_MET : TT_S_UNMET, 0, l.area, id, buf);
        o.add(TT_K_HEADING, TT_S_PLAIN, 0, l.area, id, "To get it");
        rule_lines(o, v, l.rule, -1, 0);
        return o.n;
    }
    return 0;
}
