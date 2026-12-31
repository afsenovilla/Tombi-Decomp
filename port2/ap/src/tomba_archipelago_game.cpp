/* The game side of Archipelago for Tomba!: a port of the TombaAP client
 * (tools/archipelago/tomba/client), run in-process once per guest VBlank on
 * the emulation thread instead of over an emulator connection.
 *
 * It does what the Python client does, the same way and at about the same
 * pace: the same MIPS patches at the same addresses (assembled from the
 * apworld's own .asm by tools/archipelago/gen_tomba_tables.py), the same RAM
 * reads and writes, the same per-event and per-area fixes, including the
 * TombaAP fork's (inventory counter checks, items held while a dialog is
 * open, popup text put back after use, popup fonts matched by glyph).
 * Comments name the Python each part comes from. */
#include "tomba_archipelago_game.h"
#include "tomba_archipelago_client.h"
#include "tomba_archipelago_json.h"

#include "tombi_ap_shim.h"
extern "C" {
// tomba_warp_anywhere_plugin.c: Charity Wings / Baron rules in the item menu;
// flags 1 = indoors (YAML warp_indoors), 2 = Baron without events 0x31/0x32
// (YAML start_with_baron)
void tomba_warp_rules_apply(unsigned flags);
// tomba_bunk_flowers.c: Bunk Flowers the game checks for (YAML bunk_flowers_required)
void tomba_bunk_flowers_apply(unsigned required);
// tomba_chicks.c: Chicks the 100 Year Old Man checks for (YAML chicks_required)
void tomba_chicks_apply(unsigned required);
void tomba_coconut_apply(int missing);
// tomba_ap_sprites.c: pickups drawn as what they hold (YAML archipelago_sprites); per
// location flag byte/mask: sprite (game id, 0x100 = Archipelago logo) and the vanilla item id
void tomba_ap_sprites_set(const uint32_t* addresses, const uint8_t* masks, const uint16_t* shows,
                          const uint8_t* vanilla, unsigned count);
}

#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <fstream>
#include <map>
#include <mutex>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace tomba_ap_game {
namespace {

#include "tomba_archipelago_data.inc"

/* Writes a log line. */
void log(const std::string& line) {
    std::fprintf(stdout, "archipelago: %s\n", line.c_str());
    std::fflush(stdout);
}

// ======================================================================
// Guest memory. Addresses are as the Python client writes them: RAM by its
// physical offset (0x09C10C), the scratchpad as 0x1F80xxxx, and pointers
// read from the game as they are (0x800xxxxx).
// ======================================================================

/* Turns an offset in RAM into a console address. */
uint32_t ram(uint32_t a) { return a < 0x00200000u ? (a | 0x80000000u) : a; }
/* Reads a byte of the game's memory. */
uint8_t rd8(uint32_t a) { return psx_mod_read_byte(ram(a)); }
/* Reads a 16-bit number of the game's memory. */
uint16_t rd16(uint32_t a) { return (uint16_t)(rd8(a) | (rd8(a + 1) << 8)); }
/* Reads a 32-bit number of the game's memory. */
uint32_t rd32(uint32_t a) { return (uint32_t)rd16(a) | ((uint32_t)rd16(a + 2) << 16); }
/* Writes a byte of the game's memory. */
void wr8(uint32_t a, uint8_t v) { psx_mod_write_byte(ram(a), v); }
/* Writes a 16-bit number in the game's memory. */
void wr16(uint32_t a, uint16_t v) { wr8(a, (uint8_t)v); wr8(a + 1, (uint8_t)(v >> 8)); }
/* Writes a 32-bit number in the game's memory. */
void wr32(uint32_t a, uint32_t v) { wr16(a, (uint16_t)v); wr16(a + 2, (uint16_t)(v >> 16)); }
/* Reads a block of the game's memory. */
std::vector<uint8_t> rdblock(uint32_t a, size_t n) {
    std::vector<uint8_t> out(n);
    for (size_t i = 0; i < n; ++i) out[i] = rd8(a + (uint32_t)i);
    return out;
}
/* Writes a block of the game's memory. */
void wrblock(uint32_t a, const std::vector<uint8_t>& data) {
    for (size_t i = 0; i < data.size(); ++i) wr8(a + (uint32_t)i, data[i]);
}
/* Tells whether any bit of a mask is set. */
bool get_flag(uint32_t a, uint8_t mask) { return (rd8(a) & mask) != 0; }
/* Sets or clears the bits of a mask. */
void set_flag(uint32_t a, uint8_t mask, bool set = true) {
    uint8_t v = rd8(a);
    uint8_t n = set ? (uint8_t)(v | mask) : (uint8_t)(v & ~mask);
    if (n != v) wr8(a, n);
}
// bitutils.is_address
bool is_address(uint32_t a) { return (a & 0x80000000u) != 0 && (a & 0x7F000000u) == 0; }

// constants.Addresses
namespace A {
    constexpr uint32_t AP_SCORE = 0x09BCD4;
    constexpr uint32_t LIVES = 0x09BCE8;
    constexpr uint32_t EVENT_FLAGS = 0x09C10C;
    constexpr uint32_t INVENTORY_ITEM_AMOUNT = 0x09C40C;
    constexpr uint32_t INVENTORY_STACK = 0x09C50C;
    constexpr uint32_t ARCHIPELAGO_RECEIVED_INDEX = 0x09C50A;
    constexpr uint32_t INVENTORY_COUNTER = 0x09C60C;
    constexpr uint32_t HUD_VISIBILITY = 0x0B0770;
    constexpr uint32_t HUD_VISIBILITY_TIMER = 0x0B0774;
    constexpr uint32_t PV_CURRENT_DISPLAY = 0x09BCD8;
    constexpr uint32_t PV_CURRENT_REAL = 0x0A5430;
    constexpr uint32_t PV_CURRENT_COPY = 0x0A5432;
    constexpr uint32_t PV_MAX = 0x09BCD9;
    constexpr uint32_t PV_MAX_SURPLUS = 0x09C3E8;
    constexpr uint32_t GAME_STATE_1 = 0x001FD848;
    constexpr uint32_t GAME_STATE_2 = 0x001FD84A;
    constexpr uint32_t GAME_STATE_3 = 0x001FD84C;
    constexpr uint32_t GAME_STATE_4 = 0x001FD84E;
    constexpr uint32_t FOUND_ITEMS_STACK_SIZE = 0xB3F0;
    constexpr uint32_t FOUND_ITEMS_STACK = 0xB400;
    constexpr uint32_t PLAY_SFX = 0xB140;
    constexpr uint32_t PARAM_A0 = 0xB142;
    constexpr uint32_t CUSTOM_COMMAND = 0xB141;
    constexpr uint32_t ITEM_USABILITY_SCRIPT_OFFSET_TABLE = 0x0F49F0;
    constexpr uint32_t PATCH_INTERFACE_HANDLER = 0xB150;
    constexpr uint32_t PATCH_INTERFACE_HOOK = 0x01E110;
    constexpr uint32_t PATCH_ADD_ITEM = 0x0297B0;
    constexpr uint32_t PATCH_PANTS_PICKUP = 0x04111C;
    constexpr uint32_t PATCH_POPUP = 0x0314EC;
    constexpr uint32_t PATCH_FLOWER_TEARS = ITEM_USABILITY_SCRIPT_OFFSET_TABLE + 0x0D;
    constexpr uint32_t PATCH_YANS_LUNCH_BOX = ITEM_USABILITY_SCRIPT_OFFSET_TABLE + 0x9A;
    constexpr uint32_t PATCH_RAISE_VITALITY = 0x0404E8;
    constexpr uint32_t PATCH_RAISE_LIFE = 0x040690;
    constexpr uint32_t PATCH_CLEAR_THE_FOG = 0x017ABC;
    constexpr uint32_t SELECTED_AREA = 0x09BCC8;
    constexpr uint32_t SELECTED_SECTION = 0x09BCCA;
    constexpr uint32_t INVENTORY_ACCESSIBLE = 0x09C618;
    constexpr uint32_t TOMBA_STATE = 0x09C619;
    constexpr uint32_t TOMBA_WEAPON = 0x09C61A;
    constexpr uint32_t TOMBA_PANTS = 0x09C61B;   // 0 Normal 1 Jumping 2 Dashing 3 Flash (applied on room load)
    constexpr uint32_t PURIFICATION_FLAGS = 0x9C62B;
    constexpr uint32_t MAGIC_EGGS_BROKEN_COUNT = 0x09C263;
    constexpr uint32_t GOLDEN_BOWL_STATUS = 0x09C3E7;
    constexpr uint32_t XP_RED_LEVEL = 0x09C100;
    constexpr uint32_t XP_GREEN_LEVEL = 0x09C101;
    constexpr uint32_t XP_BLUE_LEVEL = 0x09C102;
    constexpr uint32_t XP_RED_BAR = 0x09C104;
    constexpr uint32_t XP_GREEN_BAR = 0x09C105;
    constexpr uint32_t XP_BLUE_BAR = 0x09C106;
    constexpr uint32_t KILL_SWITCH = 0x09BCA0;   // handlers/player.py
}

// patcher.py
constexpr uint32_t HANDLER_HOOK_ORIGINAL = 0x03E00008u;   // "0800E003": jr ra
constexpr uint32_t HANDLER_HOOK = 0x08002C54u;            // "542C0008": j 0x8000B150
constexpr uint32_t RAISE_VITALITY_ORIGINAL = 0x3C02800Au; // "0A80023C"

// constants.CustomCommand
namespace Cmd {
    constexpr uint8_t POP_STACK = 0x01;
    constexpr uint8_t SHOW_MESSAGE = 0x02;
    constexpr uint8_t SET_MUSIC = 0x08;
    constexpr uint8_t UPDATE_TRANSITION = 0x10;
}
namespace SFX {
    constexpr uint8_t ACQUIRED = 0x0A;
    constexpr uint8_t EVENT_STARTED = 0x2A;
}
namespace Music {
    constexpr uint8_t EVENT_CLEARED = 0x02;
    constexpr uint8_t DYING = 0x03;
}
// constants.EventStatus
constexpr uint8_t UNDISCOVERED = 0x00, STARTED = 0x01, CLEARED = 0xFF;
// items.ItemBehavior
constexpr uint8_t BEHAVIOR_ORIGINAL = 2, BEHAVIOR_HANDLER = 3;

// ======================================================================
// Tables (from the generated data)
// ======================================================================

struct Section {
    uint8_t area = 0xFF, section = 0xFF;
    bool operator==(const Section& o) const { return area == o.area && section == o.section; }
    bool operator!=(const Section& o) const { return !(*this == o); }
    bool operator<(const Section& o) const { return area != o.area ? area < o.area : section < o.section; }
};

struct Tables {
    std::unordered_map<int64_t, const ItemRow*> item_by_id;
    std::unordered_map<uint8_t, const ItemRow*> item_by_game_id;
    std::unordered_map<std::string, const ItemRow*> item_by_name;
    std::unordered_map<int64_t, const LocationRow*> location_by_id;
    std::unordered_map<std::string, const LocationRow*> location_by_name;
    std::unordered_map<std::string, std::vector<int64_t>> rewards_by_event;
    std::unordered_map<std::string, uint8_t> event_id_by_name;
    std::unordered_map<uint8_t, const char*> event_name_by_id;
    std::unordered_map<std::string, Section> section_by_name;
    std::map<Section, Section> unpurified;

    Tables() {
        // Later rows win, as in the apworld's dicts (Cry and Laugh share 0xFA)
        for (const ItemRow& r : kItems) {
            item_by_id[r.id] = &r;
            item_by_game_id[r.game_id] = &r;
            item_by_name[r.name] = &r;
        }
        for (const LocationRow& r : kLocations) {
            location_by_id[r.id] = &r;
            location_by_name[r.name] = &r;
            if (r.event) rewards_by_event[r.event].push_back(r.id);
        }
        for (const EventRow& r : kEvents) {
            event_id_by_name[r.name] = r.id;
            event_name_by_id[r.id] = r.name;
        }
        for (const SectionRow& r : kSections) section_by_name[r.name] = Section{ r.area, r.section };
        for (const PurifiedRow& r : kPurified)
            unpurified[Section{ r.area, r.section }] = Section{ r.base_area, r.base_section };
    }
};
/* Lookup tables by name and by id, built once. */
const Tables& T() { static Tables t; return t; }

/* Section by its name. */
Section sec(const char* name) {
    auto it = T().section_by_name.find(name);
    if (it == T().section_by_name.end()) { log(std::string("unknown section ") + name); return Section{}; }
    return it->second;
}
// sections.Section.get_unpurified / equals
Section get_unpurified(Section s) {
    auto it = T().unpurified.find(s);
    return it == T().unpurified.end() ? s : it->second;
}
/* Tells whether two sections are the same place, purified or not. */
bool equals(Section a, Section b) { return get_unpurified(a) == get_unpurified(b); }
/* Name under which a section is stored on the server. */
std::string network_key(Section s) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "0x%02x-0x%02x", s.area, s.section);
    return buf;
}

// locations.get_name, helpers.Cleared
std::string get_name(const std::string& name, const std::string& region) { return name + " (" + region + ")"; }
/* Name of the location for clearing an event. */
std::string Cleared(const std::string& event) { return event + " Cleared"; }

/* Item by its name, or null. */
const ItemRow* item(const char* name) {
    auto it = T().item_by_name.find(name);
    return it == T().item_by_name.end() ? nullptr : it->second;
}

// ======================================================================
// Session: what the connection has said. Filled by drain_events(), on the
// launcher thread before the game starts and the emulation thread after.
// ======================================================================

std::mutex g_mutex;
std::map<std::string, std::string> g_slot_data;     // key -> JSON text
std::vector<int64_t> g_items;                       // the server's item list
std::vector<bool> g_item_notify;
std::map<uint32_t, std::string> g_item_sender;      // index -> who sent it
std::set<int64_t> g_server_checked;
std::deque<std::string> g_sent_messages;            // "Sent X to Y" popups
std::string g_death_from;
bool g_death_pending = false;
uint64_t g_session = 0;                             // bumped by reset_session

/* A yes/no setting of the seed. */
bool slot_bool(const char* key) {
    std::lock_guard<std::mutex> lock{ g_mutex };
    auto it = g_slot_data.find(key);
    return it != g_slot_data.end() && tombaap::json::parse(it->second).truthy();
}
/* A setting of the seed. */
tombaap::json::Value slot_value(const char* key) {
    std::lock_guard<std::mutex> lock{ g_mutex };
    auto it = g_slot_data.find(key);
    return it == g_slot_data.end() ? tombaap::json::Value{} : tombaap::json::parse(it->second);
}

// ======================================================================
// SHA-1, for popup glyph fingerprints (handlers/font.py uses hashlib.sha1)
// ======================================================================

/* SHA-1 of some bytes, as text. */
std::string sha1_hex(const std::vector<uint8_t>& data) {
    uint32_t h[5] = { 0x67452301u, 0xEFCDAB89u, 0x98BADCFEu, 0x10325476u, 0xC3D2E1F0u };
    std::vector<uint8_t> m = data;
    uint64_t bits = (uint64_t)data.size() * 8u;
    m.push_back(0x80);
    while (m.size() % 64 != 56) m.push_back(0);
    for (int i = 7; i >= 0; --i) m.push_back((uint8_t)(bits >> (i * 8)));
    auto rol = [](uint32_t v, int n) { return (v << n) | (v >> (32 - n)); };
    for (size_t chunk = 0; chunk < m.size(); chunk += 64) {
        uint32_t w[80];
        for (int i = 0; i < 16; ++i)
            w[i] = ((uint32_t)m[chunk + i * 4] << 24) | ((uint32_t)m[chunk + i * 4 + 1] << 16) |
                   ((uint32_t)m[chunk + i * 4 + 2] << 8) | m[chunk + i * 4 + 3];
        for (int i = 16; i < 80; ++i) w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
        for (int i = 0; i < 80; ++i) {
            uint32_t f, k;
            if (i < 20) { f = (b & c) | (~b & d); k = 0x5A827999u; }
            else if (i < 40) { f = b ^ c ^ d; k = 0x6ED9EBA1u; }
            else if (i < 60) { f = (b & c) | (b & d) | (c & d); k = 0x8F1BBCDCu; }
            else { f = b ^ c ^ d; k = 0xCA62C1D6u; }
            uint32_t t = rol(a, 5) + f + e + k + w[i];
            e = d; d = c; c = rol(b, 30); b = a; a = t;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e;
    }
    char out[41];
    for (int i = 0; i < 5; ++i) std::snprintf(out + i * 8, 9, "%08x", h[i]);
    return std::string(out, 40);
}

// Text as code points, for lengths and character tables (Python str).
std::vector<uint32_t> code_points(const std::string& s) {
    std::vector<uint32_t> out;
    for (size_t i = 0; i < s.size();) {
        unsigned char c = (unsigned char)s[i];
        uint32_t cp; size_t n;
        if (c < 0x80) { cp = c; n = 1; }
        else if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; n = 2; }
        else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; n = 3; }
        else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; n = 4; }
        else { cp = 0xFFFD; n = 1; }
        if (i + n > s.size()) { cp = 0xFFFD; n = 1; }
        for (size_t j = 1; j < n; ++j) cp = (cp << 6) | ((unsigned char)s[i + j] & 0x3F);
        out.push_back(cp);
        i += n;
    }
    return out;
}

// ======================================================================
// handlers/font.py: each area's popup character table, from its glyphs
// ======================================================================

constexpr uint32_t WFM_HEADER_SIZE = 144;
constexpr uint32_t GLYPH_HEADER_SIZE = 8;
constexpr uint32_t MAX_GLYPHS = 0x100;
constexpr uint16_t GLYPH_CODE = 0x8000;
constexpr int STRONG = 10;
constexpr const char* GLYPHS_FILE = "tomba_popup_glyphs.txt";

using Charmap = std::map<uint32_t, uint16_t>;

/* Hand-made table of letters for an area's popup font. */
Charmap hand_charmap(uint8_t area, bool* found = nullptr) {
    for (const AreaCharmap& a : kCharmaps) {
        if (a.area != area) continue;
        Charmap m;
        for (size_t i = 0; i < a.count; ++i) m[(unsigned char)a.codes[i].character] = a.codes[i].code;
        if (found) *found = true;
        return m;
    }
    if (found) *found = false;
    return {};
}
/* Table of letters used when an area has none. */
Charmap default_charmap() { return hand_charmap(kDefaultCharmapArea); }

struct Evidence { std::vector<int> unique, shared; };

struct FontMapper {
    // character -> [(fingerprint, evidence)] in the order they were learned
    std::vector<std::pair<uint32_t, std::vector<std::pair<std::string, Evidence>>>> known;
    bool have_font = false;
    std::vector<std::string> font_key;
    Charmap charmap;

    /* What is known about a character's glyph. */
    std::vector<std::pair<std::string, Evidence>>& entry_list(uint32_t character) {
        for (auto& k : known)
            if (k.first == character) return k.second;
        known.emplace_back(character, std::vector<std::pair<std::string, Evidence>>{});
        return known.back().second;
    }
    /* Evidence for one glyph of a character, created when missing. */
    Evidence& entry(uint32_t character, const std::string& fingerprint) {
        auto& list = entry_list(character);
        for (auto& e : list)
            if (e.first == fingerprint) return e.second;
        list.emplace_back(fingerprint, Evidence{});
        return list.back().second;
    }
    /* Reads a comma-separated list of areas. */
    static std::vector<int> areas(const std::string& csv) {
        std::vector<int> out;
        std::stringstream ss(csv);
        std::string part;
        while (std::getline(ss, part, ','))
            if (!part.empty()) out.push_back(std::atoi(part.c_str()));
        return out;
    }
    /* Adds evidence for a glyph. */
    void merge(uint32_t character, const std::string& fingerprint,
               const std::vector<int>& unique, const std::vector<int>& shared) {
        Evidence& e = entry(character, fingerprint);
        for (int a : unique) if (std::find(e.unique.begin(), e.unique.end(), a) == e.unique.end()) e.unique.push_back(a);
        for (int a : shared) if (std::find(e.shared.begin(), e.shared.end(), a) == e.shared.end()) e.shared.push_back(a);
    }

    FontMapper() {
        // What the apworld ships (popup_mappings/glyphs.json), then what this
        // install has learned since
        for (const GlyphEvidence& g : kGlyphs)
            merge((unsigned char)g.character, g.fingerprint, areas(g.unique_areas), areas(g.shared_areas));
        std::ifstream in(GLYPHS_FILE);
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::vector<std::string> f;
            std::stringstream ss(line);
            std::string part;
            while (std::getline(ss, part, '\t')) f.push_back(part);
            while (f.size() < 4) f.emplace_back();
            uint32_t character = (uint32_t)std::strtoul(f[0].c_str(), nullptr, 16);
            if (!f[1].empty()) merge(character, f[1], areas(f[2]), areas(f[3]));
        }
    }

    /* Writes the learned glyphs to their file. */
    void save() {
        std::ofstream out(GLYPHS_FILE, std::ios::trunc);
        out << "# Popup glyphs learned by the Archipelago client: character (hex), fingerprint,\n";
        out << "# areas where it had a glyph of its own, areas where it shared one.\n";
        auto csv = [](const std::vector<int>& v) {
            std::string s;
            for (size_t i = 0; i < v.size(); ++i) s += (i ? "," : "") + std::to_string(v[i]);
            return s;
        };
        for (auto& k : known) {
            char hex[16];
            std::snprintf(hex, sizeof(hex), "%X", k.first);
            for (auto& e : k.second)
                out << hex << '\t' << e.first << '\t' << csv(e.second.unique) << '\t' << csv(e.second.shared) << '\n';
        }
    }

    /* How sure a glyph is. */
    static int score(const Evidence& e) { return STRONG * (int)e.unique.size() + (int)e.shared.size(); }

    // FontMapper.read_font: a fingerprint per glyph ("" for none)
    static bool read_font(uint32_t address, std::vector<std::string>& fingerprints) {
        uint16_t count = rd16(address + 14);
        if (count == 0 || count > MAX_GLYPHS) return false;
        std::vector<uint8_t> table = rdblock(address + WFM_HEADER_SIZE, count * 2u);
        std::vector<uint32_t> offsets;
        uint32_t first = 0xFFFFFFFFu, last = 0;
        for (uint32_t i = 0; i < count; ++i) {
            uint32_t o = table[i * 2] | (table[i * 2 + 1] << 8);
            offsets.push_back(o);
            if (o >= WFM_HEADER_SIZE) { first = std::min(first, o); last = std::max(last, o); }
        }
        if (first == 0xFFFFFFFFu) return false;
        std::vector<uint8_t> last_header = rdblock(address + last, GLYPH_HEADER_SIZE);
        uint32_t last_size = (uint32_t)(last_header[2] | (last_header[3] << 8)) *
                             (uint32_t)(last_header[4] | (last_header[5] << 8));
        if (last - first + GLYPH_HEADER_SIZE + last_size > 0x40000) return false;
        std::vector<uint8_t> block = rdblock(address + first, last - first + GLYPH_HEADER_SIZE + last_size);
        fingerprints.clear();
        for (uint32_t offset : offsets) {
            if (offset < WFM_HEADER_SIZE || offset - first + GLYPH_HEADER_SIZE > block.size()) {
                fingerprints.emplace_back();
                continue;
            }
            size_t start = offset - first;
            uint16_t height = (uint16_t)(block[start + 2] | (block[start + 3] << 8));
            uint16_t width = (uint16_t)(block[start + 4] | (block[start + 5] << 8));
            // 4 bits a pixel; a slice past the end stops at it, as in Python
            size_t from = start + GLYPH_HEADER_SIZE;
            size_t to = std::min(block.size(), from + (size_t)width * height / 2);
            std::vector<uint8_t> digest_input{ (uint8_t)width, (uint8_t)(width >> 8),
                                               (uint8_t)height, (uint8_t)(height >> 8) };
            digest_input.insert(digest_input.end(), block.begin() + from, block.begin() + to);
            fingerprints.push_back(sha1_hex(digest_input).substr(0, 16));
        }
        return true;
    }

    /* Table of letters for the popup font that is loaded. */
    Charmap get_charmap(uint32_t wfm_address, uint8_t area_id) {
        std::vector<uint8_t> header = rdblock(wfm_address + 14, 2);
        std::vector<uint8_t> more = rdblock(wfm_address + WFM_HEADER_SIZE, 8);
        header.insert(header.end(), more.begin(), more.end());
        std::vector<std::string> key{ std::to_string(wfm_address), std::to_string(area_id),
                                      std::string(header.begin(), header.end()) };
        if (have_font && key == font_key) return charmap;

        std::vector<std::string> fingerprints;
        bool hand_found = false;
        Charmap hand = hand_charmap(area_id, &hand_found);
        if (!read_font(wfm_address, fingerprints)) {
            return hand_found ? hand : default_charmap();
        }
        std::map<std::string, int> index_of;   // first index wins
        for (size_t i = 0; i < fingerprints.size(); ++i)
            if (!fingerprints[i].empty() && !index_of.count(fingerprints[i])) index_of[fingerprints[i]] = (int)i;

        if (hand_found) learn(fingerprints, hand, area_id);

        Charmap result;
        for (auto& k : known) {
            int best = -1, best_score = 0;
            for (auto& e : k.second) {
                auto it = index_of.find(e.first);
                int s = score(e.second);
                if (it != index_of.end() && s > best_score) { best = it->second; best_score = s; }
            }
            if (best >= 0) result[k.first] = (uint16_t)(GLYPH_CODE | best);
        }
        for (auto& h : hand) result[h.first] = h.second;
        auto swapcase = [](uint32_t c) -> uint32_t {
            if (c >= 'a' && c <= 'z') return c - 32;
            if (c >= 'A' && c <= 'Z') return c + 32;
            return c;
        };
        for (auto& k : known) {
            uint32_t other = swapcase(k.first);
            if (!result.count(k.first) && other != k.first && result.count(other)) result[k.first] = result[other];
        }
        if (!hand_found && result.empty()) {
            char buf[160];
            std::snprintf(buf, sizeof(buf), "Popup font: area 0x%02X has no table and no glyphs are known yet; "
                          "visit Village of All Beginnings once to learn them", area_id);
            log(buf);
            result = default_charmap();
        }
        have_font = true;
        font_key = key;
        charmap = result;
        return result;
    }

    /* Learns glyphs from a font whose table of letters is known. */
    void learn(const std::vector<std::string>& fingerprints, const Charmap& hand, uint8_t area_id) {
        std::map<uint16_t, int> users;
        for (auto& h : hand) users[h.second]++;
        bool changed = false;
        for (auto& h : hand) {
            size_t index = h.second & 0xFF;
            if (index >= fingerprints.size() || fingerprints[index].empty()) continue;
            bool unique = users[h.second] == 1;
            Evidence& e = entry(h.first, fingerprints[index]);
            std::vector<int>& list = unique ? e.unique : e.shared;
            if (std::find(list.begin(), list.end(), (int)area_id) == list.end()) {
                list.push_back(area_id);
                changed = true;
            }
        }
        if (changed) {
            char buf[96];
            std::snprintf(buf, sizeof(buf), "Popup font: learned %zu characters (area 0x%02X)", known.size(), area_id);
            log(buf);
            save();
        }
    }
};

// ======================================================================
// The game: one per connection, on the emulation thread
// ======================================================================

enum class GameState { UNKNOWN, IN_MENU, NO_HUD, PLAYING, CUTSCENE, OPTIONS, TITLE, LOADING, DIALOGS };

// Where an item came from, for its popup (inventory.notify_acquired)
struct Origin {
    bool from_server = false;   // from the server's list (else found or given here)
    std::string sender;         // who sent it, when known
};

// handlers/door.py
struct Door { uint32_t address; uint8_t mask; };
constexpr Door BACCUS_DOOR{ 0x09C258, 0x02 };
constexpr Door FOAB_UNDERGROUND_MAZE_DOOR{ 0x09C355, 0x01 };

// handlers/inventory.py
namespace Weapons { constexpr uint8_t NOTHING = 0x01; }
constexpr int INVENTORY_STACK_SIZE = 0xFF;
constexpr int ITEM_MAX_AMOUNT = 99;

// entity/event_entity.py
constexpr uint32_t EVENT_CHAR_ADDRESS = 0x0B0B88;
constexpr uint32_t EVENT_CHAR_COUNT = 0x2D;
constexpr uint32_t EVENT_CHAR_START_X_ADDRESS = 0x0774F2;
constexpr uint32_t EVENT_CHAR_START_Y_ADDRESS = 0x0774F4;
constexpr uint32_t EVENT_CHAR_HANDLER_ARRAY_ADDRESS = 0x1F80033C;
constexpr uint32_t CHARACTER_SLOTS_COUNT = 0x1F80023A;
constexpr uint32_t CHARACTER_SLOTS_ADDRESSES = 0x1F80020C;
constexpr int LETTER_WIDTH = 0x14, WHITESPACE_WIDTH = 0x10, LETTER_HEIGHT = 0x20;
constexpr size_t MAX_EVENT_MESSAGE_SIZE = 32, MAX_EVENT_MESSAGE_LINE_SIZE = 17;
constexpr uint16_t EVENT_CUBE_TYPE = 0x7D16;
constexpr uint32_t ENTITY_SIZE = 0xD4;

/* Glyph of a character in the event title font. */
uint8_t event_glyph(char c) {
    static const std::map<char, uint8_t> glyphs = {
        {'a',0x0D},{'b',0x31},{'c',0x13},{'d',0x0F},{'e',0x14},{'f',0x2D},{'g',0x20},{'h',0x18},
        {'i',0x1D},{'j',0x34},{'k',0x24},{'l',0x15},{'m',0x25},{'n',0x0E},{'o',0x1F},{'p',0x10},
        {'q',0x2B},{'r',0x0C},{'s',0x12},{'t',0x16},{'u',0x22},{'v',0x2E},{'w',0x27},{'x',0x2F},
        {'y',0x23},{'z',0x37},{'A',0x03},{'B',0x0A},{'C',0x00},{'D',0x06},{'E',0x02},{'F',0x1E},
        {'G',0x0B},{'H',0x21},{'I',0x2A},{'J',0x34},{'K',0x2C},{'L',0x01},{'M',0x08},{'N',0x36},
        {'O',0x1B},{'P',0x26},{'Q',0x2B},{'R',0x04},{'S',0x29},{'T',0x17},{'U',0x07},{'V',0x35},
        {'W',0x1C},{'X',0x2F},{'Y',0x09},{'Z',0x37},{'!',0x05},{'?',0x28},{'\'',0x11},{'+',0x32},
        {'=',0x33},{'.',0x2B},{',',0x30},{'0',0x1A},{'1',0x19},{'2',0x2B},{'3',0x2B},{'4',0x2B},
        {'5',0x38},{'6',0x2B},{'7',0x2B},{'8',0x39},{'9',0x2B},
    };
    auto it = glyphs.find(c);
    return it == glyphs.end() ? 0x2B : it->second;
}

// textwrap.wrap(text, width): greedy, words broken after hyphens and when
// longer than a line
std::vector<std::string> wrap(const std::string& text, size_t width) {
    std::vector<std::string> chunks;
    std::string word;
    auto flush = [&]() { if (!word.empty()) { chunks.push_back(word); word.clear(); } };
    for (size_t i = 0; i < text.size(); ++i) {
        char c = text[i];
        if (c == ' ' || c == '\t' || c == '\n') { flush(); continue; }
        word += c;
        if (c == '-' && word.size() > 1 && std::isalpha((unsigned char)word[word.size() - 2]) &&
            i + 1 < text.size() && std::isalpha((unsigned char)text[i + 1])) {
            chunks.push_back(word + "\x01");   // a hyphen piece: no space after it
            word.clear();
        }
    }
    flush();
    std::vector<std::string> lines;
    std::string line;
    bool line_ends_hyphen = false;
    for (std::string chunk : chunks) {
        bool hyphen = !chunk.empty() && chunk.back() == '\x01';
        if (hyphen) chunk.pop_back();
        for (;;) {
            size_t joined = line.empty() ? chunk.size() : line.size() + (line_ends_hyphen ? 0 : 1) + chunk.size();
            if (joined <= width) {
                if (!line.empty() && !line_ends_hyphen) line += ' ';
                line += chunk;
                break;
            }
            if (chunk.size() > width) {
                // break_long_words: fill what is left of this line
                size_t used = line.empty() ? 0 : line.size() + (line_ends_hyphen ? 0 : 1);
                size_t room = width > used ? width - used : 0;
                if (room == 0) { lines.push_back(line); line.clear(); line_ends_hyphen = false; continue; }
                if (!line.empty() && !line_ends_hyphen) line += ' ';
                line += chunk.substr(0, room);
                chunk = chunk.substr(room);
                lines.push_back(line);
                line.clear();
                line_ends_hyphen = false;
                continue;
            }
            lines.push_back(line);
            line.clear();
            line_ends_hyphen = false;
        }
        line_ends_hyphen = hyphen;
    }
    if (!line.empty()) lines.push_back(line);
    return lines;
}

struct Game {
    uint64_t session = 0;
    bool won = false;

    // client.py sent_checks: sent by us or checked on the server
    std::set<int64_t> sent;
    std::vector<int64_t> outgoing;          // sent at the end of the frame

    Section section;                        // game.py section
    bool should_update_entrances = false;

    // events.py
    std::array<uint8_t, 0xFF> event_states{};
    struct EventCommand { uint8_t id; uint8_t status; bool silent; };
    std::vector<EventCommand> event_commands;
    bool events_initialized = false;

    // inventory.py
    int inventory_stack_size = 0;
    std::deque<const ItemRow*> given_items;
    bool held_logged = false;

    // player.py
    int lives = 0;
    bool dying = false;

    // game_state.py
    GameState previous_status = GameState::TITLE;

    // message.py
    std::deque<std::string> wfm_queue;
    std::deque<std::pair<std::string, bool>> event_queue;
    bool borrowed = false;
    uint32_t borrowed_wfm = 0, borrowed_entry = 0;
    std::vector<uint8_t> borrowed_original;
    std::string wait_reason;
    uint32_t wfm_address = 0, wfm_dialog_table = 0;
    uint16_t wfm_dialog_table_offset = 0;
    FontMapper font;

    // Items from the server waiting for their sender's name
    uint32_t sender_wait_index = 0xFFFFFFFFu;
    int sender_wait_ticks = 0;

    std::mt19937 rng{ std::random_device{}() };

    // ---------------- game_state.py ----------------

    /* Tells whether the on-screen display is visible. */
    bool is_hud_visible() { return rd8(A::HUD_VISIBILITY) == 0x01 && rd8(A::HUD_VISIBILITY_TIMER) == 0x01; }
    /* Tells whether the player can open the inventory. */
    bool inventory_accessible() { return rd8(A::INVENTORY_ACCESSIBLE) != 0x00; }
    /* The game's third state number, limited to the known values. */
    uint8_t game_state_3() {
        uint8_t s = rd8(A::GAME_STATE_3);
        return s <= 0x07 ? s : 0x07;   // unknown values read as LOADING
    }

    /* What the game is doing: title, playing, menu and so on. */
    GameState get_status() {
        uint8_t s1 = rd8(A::GAME_STATE_1);
        if (s1 < 0x01 || s1 > 0x04) s1 = 0x04;
        if (s1 == 0x01) {
            uint8_t s2 = rd8(A::GAME_STATE_2);
            if (s2 > 0x01) s2 = 0x00;
            if (s2 == 0x00) return GameState::CUTSCENE;
            uint8_t s3 = game_state_3();
            if (s3 == 0x07) return GameState::LOADING;
            if (s3 == 0x03) return GameState::IN_MENU;
            if (s3 == 0x00) return GameState::LOADING;
            if (is_hud_visible()) return GameState::PLAYING;
            if (inventory_accessible()) return GameState::NO_HUD;
            return GameState::DIALOGS;
        }
        if (s1 == 0x02) return GameState::OPTIONS;
        return GameState::TITLE;
    }
    /* Tells whether a state means that the player is playing. */
    static bool is_playing(GameState s) {
        return s == GameState::PLAYING || s == GameState::NO_HUD || s == GameState::DIALOGS;
    }
    /* Tells whether the player is playing. */
    bool is_playing() { return is_playing(get_status()); }
    /* Tells whether a state means that the menu is open. */
    static bool is_in_menu(GameState s) { return s == GameState::IN_MENU; }
    /* Tells whether the menu is open. */
    bool is_in_menu() { return is_in_menu(get_status()); }
    /* Tells whether a game is loaded. */
    bool has_game_in_progress() { GameState s = get_status(); return is_in_menu(s) || is_playing(s); }

    /* Notices the changes of state, such as closing the menu. */
    void update_status() {
        GameState status = get_status();
        if (is_playing(status) && is_in_menu(previous_status)) on_close_menu();
        previous_status = status;
    }
    /* Runs when the menu is closed. */
    void on_close_menu() {
        if (slot_bool("entrance_randomization")) {
            const ItemRow* wings = item(I::CHARITY_WINGS);
            if (wings && get_item_amount(wings->game_id) < 1) give_item(wings);
        }
    }

    // ---------------- game.py ----------------

    /* Plays a sound effect. */
    void play_sfx(uint8_t id) { wr8(A::PLAY_SFX, id); }
    /* Reads the flags of the custom commands. */
    uint8_t get_command(uint8_t mask = 0xFF) { return rd8(A::CUSTOM_COMMAND) & mask; }
    /* Asks the game's patch for a custom command. */
    void set_command(uint8_t mask) { wr8(A::CUSTOM_COMMAND, (uint8_t)(rd8(A::CUSTOM_COMMAND) | mask)); }
    /* Changes the music. */
    void set_music(uint8_t id) { wr8(A::PARAM_A0, id); set_command(Cmd::SET_MUSIC); }

    /* Number of received items stored in the save; false when not patched. */
    bool get_saved_index(uint32_t& index) {
        if (!is_patched()) return false;
        index = ((uint32_t)rd8(A::ARCHIPELAGO_RECEIVED_INDEX) << 8) | rd8(A::ARCHIPELAGO_RECEIVED_INDEX + 1);
        return true;
    }
    /* Stores the number of received items in the save. */
    void set_saved_index(uint32_t index) {
        wr8(A::ARCHIPELAGO_RECEIVED_INDEX, (uint8_t)(index >> 8));
        wr8(A::ARCHIPELAGO_RECEIVED_INDEX + 1, (uint8_t)index);
    }

    /* Prepares a new game for the seed's settings. */
    void on_new_game_start() {
        if (slot_bool("open_world")) open_world_start();
        if (!slot_bool("entrance_randomization")) return;
        clear(E::A_DRINK_FOR_GROWNUPS, true);
        clear(E::ROAD_TO_BACCUS_LAKE, true);
        clear(E::CLEAR_THE_FOG, true);
        open(BACCUS_DOOR);
        wr8(0x09C368, 0x01);   // no Clock Tower cinematic (wrong door transition)
    }

    // Open world (apworld option open_world): the events the apworld lists are
    // cleared at once (their checks are logic events there, not locations) or
    // only started (open_world_started_events: their checks stay), and Tomba
    // wears the pants the slot names (open_world_pants: pants byte, 2 =
    // Dashing, 1 Jumping, 3 Flash, 0 = leave them; the player can keep a gate
    // closed in the YAML), which show from the next room load. Abilities
    // (open_world_abilities: bits of the ability word 8009BCEC, 0x40 = Animal
    // Dash) are set without their events: A Hungry Monkey still takes Bananas.
    static std::vector<uint8_t> slot_event_ids(const char* key) {
        std::vector<uint8_t> out;
        tombaap::json::Value ids = slot_value(key);
        for (const tombaap::json::Value& v : ids.items) {
            int64_t id = v.as_int(-1);
            if (id >= 0 && id <= 0xFF && T().event_name_by_id.count((uint8_t)id)) out.push_back((uint8_t)id);
        }
        return out;
    }
    // Open world opens the Fog gate (event 0x02 Clear the Fog cleared at the start)
    bool open_world_clears_fog() {
        if (!slot_bool("open_world")) return false;
        for (uint8_t id : slot_event_ids("open_world_cleared_events"))
            if (std::string(T().event_name_by_id.at(id)) == E::CLEAR_THE_FOG) return true;
        return false;
    }

    // The gates are opened as the new game starts (on_new_game_start); a client
    // that connects after that (a slow server) never saw it. Every event the
    // open world clears is meant to be cleared from the start, so whenever one
    // was never touched (in play, events read), open them now. An event the
    // game has moved on itself (a scene that starts it again, as Baccus
    // Village's drunk does) is left to the game: clearing it mid-scene broke it.
    void ensure_open_world() {
        if (!slot_bool("open_world") || !is_playing() || !events_initialized || !event_commands.empty()) return;
        give_open_world_abilities();
        for (uint8_t id : slot_event_ids("open_world_cleared_events"))
            if (event_states[id] == UNDISCOVERED) {
                log("Open world: the start gates were not open (connected late?)");
                open_world_start();
                return;
            }
    }

    // Ability bits are in the word's low byte; a new game or an old save gets them alike
    // and the purification bits (open_world_purified: 0x04 = the Lava Caves
    // fire out; the Green pig stays to be caught, tomba_green_pig.c)
    void give_open_world_abilities() {
        int64_t bits = slot_value("open_world_abilities").as_int(0) & 0xFF;
        if (bits && (rd8(A_ABILITIES) & bits) != bits) {
            log("Open world: giving the start abilities");
            wr8(A_ABILITIES, (uint8_t)(rd8(A_ABILITIES) | bits));
        }
        int64_t pure = slot_value("open_world_purified").as_int(0) & 0xFF;
        if (pure && (rd8(A::PURIFICATION_FLAGS) & pure) != pure) {
            log("Open world: putting out the start fires");
            wr8(A::PURIFICATION_FLAGS, (uint8_t)(rd8(A::PURIFICATION_FLAGS) | pure));
        }
    }
    static constexpr uint32_t A_ABILITIES = 0x09BCEC;

    /* Opens the first gates for the open world setting. */
    void open_world_start() {
        log("Open world: opening the start gates");
        for (uint8_t id : slot_event_ids("open_world_cleared_events")) {
            const char* name = T().event_name_by_id.at(id);
            clear(name, true);
            // The Haunted Mansion gate: open Baccus Village's door as well, as
            // the entrance randomizer does when it clears these events.
            if (std::string(name) == E::A_DRINK_FOR_GROWNUPS) open(BACCUS_DOOR);
            // The Lava Caves Fire gate: the caves purified (the fire is gone
            // from the next room load), as catching the Green pig does.
            if (std::string(name) == E::LAVA_CAVES)
                wr8(A::PURIFICATION_FLAGS, (uint8_t)(rd8(A::PURIFICATION_FLAGS) | 0x04));
        }
        for (uint8_t id : slot_event_ids("open_world_started_events")) {
            const char* name = T().event_name_by_id.at(id);
            if (get_event_state(name) == UNDISCOVERED) start(name, true);
        }
        int64_t pants = slot_value("open_world_pants").as_int(0);
        if (pants >= 1 && pants <= 3) wr8(A::TOMBA_PANTS, (uint8_t)pants);
        give_open_world_abilities();
    }

    /* Applies the game's patches when they are needed. */
    void patch_game() {
        // Clear the Fog set as the new game is made, before its first room
        // loads: set later (open_world_start), the first room has already
        // fenced the camera at the wind wall until the next load.
        if (patcher_patch_game() && (slot_bool("entrance_randomization") || open_world_clears_fog()))
            patch_clear_the_fog();
        if (is_in_menu()) check_inventory_patch();
    }

    /* Keeps the menu's changes in place while it is open. */
    void check_inventory_patch() {
        if (!is_in_menu()) return;
        if (rd8(A::GAME_STATE_4) != 0x03) return;
        wr8(A::PATCH_YANS_LUNCH_BOX, 0x00);              // Yan's Lunch Box can't be eaten
        if (rd8(A::PATCH_FLOWER_TEARS) == 0x00) return;  // already
        if (section != sec("CHARITY_SQUARE") || is_purified_forest_of_100_flowers()) return;
        wr8(A::PATCH_FLOWER_TEARS, 0x00);
    }

    /* Notices when the player enters another section. */
    void update_section() {
        Section new_section{ rd8(A::SELECTED_AREA), rd8(A::SELECTED_SECTION) };
        GameState status = get_status();
        if (status == GameState::TITLE) section = Section{};
        if (new_section != section && is_playing(status)) {
            Section old_section = section;
            section = new_section;
            should_update_entrances = true;
            handle_leaving(old_section, new_section);
            handle_entering(new_section, old_section);
        }
        if (is_in_menu(status)) {
            should_update_entrances = true;
        } else if (should_update_entrances) {
            if (update_transitions(new_section)) should_update_entrances = false;
        }
    }

    // ---------------- patcher.py ----------------

    /* Writes instructions in the game's memory. */
    static void write_code(uint32_t address, const uint32_t* words, size_t count) {
        for (size_t i = 0; i < count; ++i) psx_mod_write_code_word(ram(address + (uint32_t)(i * 4)), words[i]);
    }
    /* Tells whether there is nothing left to patch. */
    bool is_patched_or_unloaded() { return tombi_host_patched() != 0; }
    /* Tells whether the game is patched. */
    bool is_patched() { return tombi_host_patched() != 0; }
    /* Applies the custom code, once. */
    bool patcher_patch_game() {
        if (is_patched_or_unloaded()) return false;
        log("Patching custom methods...");
        tombi_host_set_patched();
        log("Game patched");
        return true;
        write_code(A::PATCH_RAISE_VITALITY, kPatch_raise_vitality, sizeof(kPatch_raise_vitality) / 4);
        write_code(A::PATCH_RAISE_LIFE, kPatch_raise_life, sizeof(kPatch_raise_life) / 4);
        write_code(A::PATCH_ADD_ITEM, kPatch_add_item, sizeof(kPatch_add_item) / 4);
        write_code(A::PATCH_INTERFACE_HANDLER, kPatch_interface, sizeof(kPatch_interface) / 4);
        const uint32_t hook = HANDLER_HOOK, nop = 0;
        write_code(A::PATCH_INTERFACE_HOOK, &hook, 1);
        write_code(A::PATCH_PANTS_PICKUP, &nop, 1);   // Tomba can grab pants he owns
        write_code(A::PATCH_POPUP, &nop, 1);          // no "Acquired!" appended
        log("Game patched");
        return true;
    }
    /* Turns on the change that clears the fog. */
    void patch_clear_the_fog() {
        tombi_host_fog(1);
        return;
        write_code(A::PATCH_CLEAR_THE_FOG, kPatch_clear_the_fog, sizeof(kPatch_clear_the_fog) / 4);
    }

    // ---------------- check.py / client.py check_locations ----------------

    // filter_locations_from_options: whether the slot has this location
    bool in_slot(const LocationRow& r) {
        if (!slot_bool("cleared_event_rewards") && !r.item_location) return false;
        if (slot_bool("entrance_randomization") && r.er_forced) return false;
        if (!slot_bool("bonus_chests_randomized") && r.bonus_chest) return false;
        if (is_leaf_butterfly_row(r) && !butterflies_randomized()) return false;
        return true;
    }

    // ---------------- Leaf Butterflies ----------------
    // leaf_butterflies_randomized off: the 29 caught in the wild are not
    // checks (and, as every pickup, give nothing: the handler keeps them);
    // the Leaf Butterflies are items of the pool. leaf_butterflies_required:
    // how many the hand-in needs. The game's own count is 29, over any number
    // of visits: what Tomba lets go stays in the cage (the count at 0x09C217,
    // one from the start), so the cage's and the held ones count together. In
    // Charity Square, before or after the forest is purified (another area
    // number), with enough of them the rest is lent, and taken back on leaving
    // without handing them in.
    static bool is_leaf_butterfly_row(const LocationRow& r) {
        return r.trigger_address && std::strncmp(r.name, "Leaf Butterfly ", 15) == 0;
    }
    /* Tells whether the leaf butterflies are part of the seed. */
    bool butterflies_randomized() { return slot_value("leaf_butterflies_randomized").as_int(1) != 0; }
    /* How many leaf butterflies the seed asks for. */
    int butterflies_required() {
        int64_t n = slot_value("leaf_butterflies_required").as_int(29);
        return n >= 0 && n <= 29 ? (int)n : 29;
    }

    static constexpr int GAME_BUTTERFLIES = 29;
    static constexpr uint32_t A_BUTTERFLY_CAGE = 0x09C217;
    /* How many butterflies are in the cage. */
    int butterflies_in_cage() { return std::max(rd8(A_BUTTERFLY_CAGE) - 1, 0); }
    int butterflies_lent = 0;
    int butterflies_with_loan = 0;   // held once lent: still that many on leaving = not handed in

    // Adds without the "Found" message (the item list too if it was not held)
    void add_silently(const ItemRow* it, int amount) {
        uint8_t counter = get_inventory_counter();
        if (get_item_amount(it->game_id) == 0) {
            std::vector<uint8_t> stack = rdblock(A::INVENTORY_STACK, INVENTORY_STACK_SIZE);
            if (std::find(stack.begin(), stack.begin() + counter, it->game_id) == stack.begin() + counter) {
                if (counter >= 0xFF) return;
                stack.insert(stack.begin(), it->game_id);
                stack.pop_back();
                wrblock(A::INVENTORY_STACK, stack);
                wr8(A::INVENTORY_COUNTER, (uint8_t)(counter + 1));
            }
        }
        set_item_amount(it->game_id, get_item_amount(it->game_id) + amount);
    }

    /* Keeps the butterfly cage in step with the received ones. */
    void update_butterflies() {
        const ItemRow* lb = item(I::LEAF_BUTTERFLY);
        if (!lb) return;
        if (get_status() == GameState::TITLE) {
            butterflies_lent = 0;
            return;
        }
        const bool handed_in = is_cleared(E::LEAF_BUTTERFLIES);
        const bool there = has_game_in_progress() && equals(section, sec("CHARITY_SQUARE")) && !handed_in;
        if (butterflies_lent > 0) {
            if (there) return;
            // Left without handing them in: the loan back (unless the
            // inventory is another one now, a save loaded)
            if (!handed_in && get_item_amount(lb->game_id) >= butterflies_with_loan) remove_item(lb, butterflies_lent);
            butterflies_lent = 0;
            return;
        }
        if (!there) return;
        const int required = butterflies_required();
        const int held = get_item_amount(lb->game_id);
        const int total = held + butterflies_in_cage();
        if (required >= GAME_BUTTERFLIES || total < required || total >= GAME_BUTTERFLIES) return;
        add_silently(lb, GAME_BUTTERFLIES - total);
        butterflies_lent = GAME_BUTTERFLIES - total;
        butterflies_with_loan = held + butterflies_lent;
        log("Leaf Butterflies: " + std::to_string(held) + " held, " + std::to_string(total - held) + " in the cage, " +
            std::to_string(required) + " needed: the rest lent for the hand-in");
    }
    /* Tells whether a location is in the seed and not checked yet. */
    bool is_missing(const LocationRow& r) { return in_slot(r) && !sent.count(r.id); }

    /* Reports locations as checked. */
    void check_locations(const std::vector<int64_t>& raw) {
        std::vector<int64_t> ids;
        for (int64_t id : raw)
            if (!sent.count(id)) ids.push_back(id);
        if (ids.empty()) return;
        for (int64_t id : ids) {
            sent.insert(id);
            outgoing.push_back(id);
        }
        for (int64_t id : ids) {
            auto it = T().location_by_id.find(id);
            if (it != T().location_by_id.end()) handle_location(it->second->name);
        }
    }
    /* Location by its name, or null. */
    const LocationRow* location(const std::string& name) {
        auto it = T().location_by_name.find(name);
        if (it == T().location_by_name.end()) { log("unknown location " + name); return nullptr; }
        return it->second;
    }
    /* Reports one location and marks it in the game. */
    void check_row(const LocationRow& r) {
        check_locations({ r.id });
        if (r.at_address) set_flag(r.at_address, r.at_mask);
    }
    /* Reports a location by its name and region. */
    void check(const std::string& location_name, const std::string& region_name) {
        if (const LocationRow* r = location(get_name(location_name, region_name))) check_row(*r);
    }
    // "Drown a Second Time" is the jungle lesson stage (8009C3E0) reaching 1: the
    // bridge breaks and Charles fishes Tomba out. Swimming learned first (open
    // world) means Tomba just swims in the river, so the stage never moves and
    // the check could never be had: it is sent when he reaches the river instead.
    // Sent only, never flagged: its flag bit is the stage itself.
    void drown_a_second_time_by_swimming() {
        if (const LocationRow* r = location(get_name("Drown a Second Time", R::MASAKARI_JUNGLE)))
            if (!sent.count(r->id)) {
                log("Drown a Second Time: Tomba swims, so reaching the river counts");
                check_locations({ r->id });
            }
    }
    /* Tells whether a location was checked. */
    bool is_checked(const std::string& location_name, const std::string& region_name) {
        const LocationRow* r = location(get_name(location_name, region_name));
        return r && sent.count(r->id);
    }

    /* Looks for newly checked locations in the game's memory. */
    void update_locations() {
        if (!has_game_in_progress()) return;
        for (const LocationRow& r : kLocations) {
            if (!r.at_address || !is_missing(r)) continue;
            if (get_flag(r.at_address, r.at_mask)) check_row(r);
        }
        for (const LocationRow& r : kLocations) {
            if (!r.trigger_address || !is_missing(r)) continue;
            uint8_t v = rd8(r.trigger_address);
            if (r.trigger_values[v >> 5] & (1u << (v & 31))) check_row(r);
        }
        if (get_flag(0x09C1BD, 0xFF)) on_campfire_extinguished();
        // 8009C215 is the bucket's progress, not bits: 1-3 found, 4 filled. A
        // Bucket from Archipelago filled at the Watch Tower takes it straight
        // to 4 and the Wobbly Wharf bucket is gone, so "Find a bucket" (1-3)
        // could never be had. Sent only: writing its bits would break the value.
        if (get_flag(0x09C215, 0x04)) {
            const LocationRow* r = location(get_name("Find a bucket", R::WOBBLY_WHARF));
            if (r && is_missing(*r)) {
                log("Find a bucket: the bucket is already filled, so it counts");
                check_locations({ r->id });
            }
        }
    }

    /* Runs what follows from checking a location. */
    void handle_location(const std::string& name) {
        if (name == get_name(L::GOLDEN_FRUIT, R::BACCUS_VILLAGE)) on_golden_fruit();
        else if (name == get_name(L::CAMPFIRE, R::FOREST_OF_100_FLOWERS)) on_campfire();
    }
    // The bucket of water can no longer be had once the campfire is out
    void on_campfire_extinguished() { check(L::FILL_THE_BUCKET, R::WATCH_TOWER); }
    /* Runs when the campfire's food is taken. */
    void on_campfire() {
        if (is_cleared(E::SOMETHINGS_COOKIN)) clear(E::SOMETHINGS_COOKIN);
    }
    /* Runs when the golden fruit is taken. */
    void on_golden_fruit() {
        check(L::SOME_CHEESE_PLEASE_1, R::BACCUS_VILLAGE);
        check(L::SOME_CHEESE_PLEASE_2, R::BACCUS_VILLAGE);
    }

    // ---------------- events.py ----------------

    /* Finds an event's number by its name. */
    bool event_id(const std::string& name, uint8_t& id) {
        auto it = T().event_id_by_name.find(name);
        if (it == T().event_id_by_name.end()) { log("unknown event " + name); return false; }
        id = it->second;
        return true;
    }
    /* State of an event. */
    uint8_t get_event_state(const std::string& name) {
        uint8_t id;
        if (!event_id(name, id)) return STARTED;
        uint8_t v = event_states[id];
        return (v == UNDISCOVERED || v == STARTED || v == CLEARED) ? v : STARTED;
    }
    /* Changes the state of an event; silent leaves out the notice. */
    void set_event_state(const std::string& name, uint8_t status, bool silent = false) {
        uint8_t id;
        if (event_id(name, id)) event_commands.push_back({ id, status, silent });
    }
    /* Marks an event as cleared. */
    void clear(const std::string& name, bool silent = false) { set_event_state(name, CLEARED, silent); }
    /* Marks an event as not found. */
    void forget(const std::string& name) { set_event_state(name, UNDISCOVERED); }
    /* Marks an event as started. */
    void start(const std::string& name, bool silent = false) { set_event_state(name, STARTED, silent); }
    /* Tells whether an event is cleared. */
    bool is_cleared(const std::string& name) {
        const LocationRow* r = location(Cleared(name));
        return r && sent.count(r->id);
    }

    /* Applies a queued change of event state. */
    void apply_event_state(const EventCommand& c) {
        const char* name = T().event_name_by_id.at(c.id);
        uint8_t previous = get_event_state(name);
        wr8(A::EVENT_FLAGS + c.id, c.status);
        if (c.status != UNDISCOVERED && previous != c.status && !c.silent) print_event(name, c.status == CLEARED);
    }

    /* Notices the events that changed, and applies the queued changes. */
    void update_events() {
        check_game_event_updates();
        handle_event_commands();
    }
    /* Compares the events' states with the last ones. */
    void check_game_event_updates() {
        std::array<uint8_t, 0xFF> old_states = event_states;
        std::vector<uint8_t> now = rdblock(A::EVENT_FLAGS, 0xFF);
        std::copy(now.begin(), now.end(), event_states.begin());
        for (uint32_t id = 0; id < 0xFF; ++id) {
            if (old_states[id] == event_states[id]) continue;
            auto it = T().event_name_by_id.find((uint8_t)id);
            if (it == T().event_name_by_id.end()) continue;
            std::string name = it->second;
            uint8_t v = event_states[id];
            if (v == UNDISCOVERED || v == STARTED) continue;
            if (v == CLEARED) {
                // client.on_event_cleared, then the event's rewards
                if (const LocationRow* r = location(Cleared(name))) check_locations({ r->id });
                auto rewards = T().rewards_by_event.find(name);
                if (rewards != T().rewards_by_event.end()) check_locations(rewards->second);
                handle_event(name);
            }
            // Other values: multi-step events (Beginner's Dwarf Language)
            handle_event_value(name, v);
        }
        events_initialized = true;
    }
    /* Applies the queued event changes when the game allows it. */
    void handle_event_commands() {
        if (is_playing() || !events_initialized) {
            std::vector<EventCommand> commands;
            commands.swap(event_commands);
            for (const EventCommand& c : commands) apply_event_state(c);
        }
    }

    /* Reacts to an event's new value. */
    void handle_event_value(const std::string& name, uint8_t value) {
        // Softlock when all dwarves are saved but the language is not learned
        if (name == E::SAVE_THE_DWARVES && value == 0x08) clear(E::BEGINNERS_DWARF_LANGUAGE);
    }

    /* Starts the beginner's dwarf language event. */
    void start_beginner_dwarf_language() {
        start(E::BEGINNERS_DWARF_LANGUAGE);
        wr8(0x09C214, 0x05);   // event giver state, so it starts properly
    }
    /* Clears the "I can't swim" event. */
    void clear_i_cant_swim() {
        clear(E::I_CANT_SWIM);
        wr8(0x09C3E0, 0x04);   // the river can be reached
    }
    /* Clears the "Save the dwarves" event. */
    void clear_save_the_dwarves() {
        clear(E::SAVE_THE_DWARVES);
        wr8(0x09C244, 0x01);
    }

    /* Reports the locations that an event gives. */
    void handle_event(const std::string& n) {
        if (n == E::HIDE_AND_GO_SEEK) {
            // Take Out stays open: tomba_yan.c keeps Yan in the mansion's
            // Trap Room while it is started and his Lunch Box is held, so
            // the player hands it in
            check(L::FIND_MY_SON, R::HIDDEN_VILLAGE);
        } else if (n == E::TAKE_OUT) {
            // The other way round: once Take Out is done the hiding boy is
            // gone, so Hide and Go Seek can never be cleared in the game
            if (get_event_state(E::HIDE_AND_GO_SEEK) != CLEARED) {
                log("Take Out cleared first: Hide and Go Seek can no longer be done, clearing it");
                clear(E::HIDE_AND_GO_SEEK);
            }
        } else if (n == E::TEARS_FROM_A_FLOWER) {
            // The Mushroom Forest man who gives the Tear Jar is gone once the
            // tears are collected (his actor finishes at once when 0x28 is
            // cleared): with the Tear Jar from Archipelago he was never met
            check("Tear Jar", R::MUSHROOM_FOREST);
        } else if (n == E::LOOK_AND_SEE) {
            check(L::TELESCOPE, R::WATCH_TOWER);
        } else if (n == E::WHERED_THE_LIGHTS_GO) {
            check(L::FIRE_STARTER, R::DWARF_VILLAGE);
        } else if (n == E::I_WANT_A_SILVER_MEDAL) {
            clear(E::I_WANT_A_BRONZE_MEDAL);
        } else if (n == E::THE_HAUNTED_MANSION) {
            clear(E::PAINTING_OF_A_BIG_KEY);
            clear(E::THE_HAUNTED_PIG_BAG);
            clear(E::BREAK_THE_MAGIC_EGG);
            check(L::PAINTING_OF_A_BIG_KEY, R::THIEFS_ROOM_THREE);   // Sections.THIEFS_ROOM_THREE.name
            wr8(A::MAGIC_EGGS_BROKEN_COUNT, 0xFF);
        } else if (n == E::LAVA_CAVES) {
            clear(E::THE_FIRE_PIG_BAG);
            check(L::CHARLES_PANTS, R::LAVA_CAVES);
        } else if (n == E::THE_100_FLOWER_FOREST) {
            clear(E::THE_EVIL_PIG_BAG);
            clear_save_the_dwarves();
            if (get_event_state(E::BEGINNERS_DWARF_LANGUAGE) == UNDISCOVERED) start_beginner_dwarf_language();
        } else if (n == E::PHOENIX_MOUNTAIN) {
            clear(E::A_STORMY_PIG_BAG);
            clear(E::TO_PHOENIX_MOUNTAIN);
            // Sealed before first going up: speaking to the Phoenix guy would softlock
            if (get_event_state(E::THE_MOUSE_PIG_BAG) == UNDISCOVERED) start(E::THE_MOUSE_PIG_BAG);
            open(BACCUS_DOOR);
        } else if (n == E::BACCUS_VILLAGE) {
            clear(E::THE_MOUSE_PIG_BAG);
            check(L::CENTRAL_PARK_CHEST, R::CENTRAL_PARK);   // no longer reachable
            open(BACCUS_DOOR);
            clear(E::A_DRINK_FOR_GROWNUPS);
            clear(E::ROAD_TO_BACCUS_LAKE);
        } else if (n == E::THE_DEEP_JUNGLE_PIG) {
            clear(E::THE_JUNGLE_PIG_BAG);
            clear(E::A_REFRESHING_DRINK);   // else Tomba learns to swim in the trees
            clear_i_cant_swim();
        } else if (n == E::TRICK_VILLAGE) {
            clear(E::THE_UNDERWATER_PIG_BAG);
        } else if (n == E::BREAK_THE_RUSTY_DOOR) {
            // Let's Ride the Raft cleared now would softlock We Need Power
            if (get_event_state(E::WE_NEED_POWER) != CLEARED) forget(E::LETS_RIDE_THE_RAFT);
            clear(E::I_NEED_A_BOMB);
            finish_we_need_power();
        } else if (n == E::WE_NEED_POWER) {
            if (is_cleared(E::LETS_RIDE_THE_RAFT)) clear(E::LETS_RIDE_THE_RAFT);
        } else if (n == E::A_REAL_EVIL_PIG) {
            on_victory();
        } else if (n == E::SOMETHINGS_COOKIN) {
            // Kept going until the campfire location is done
            if (!is_checked(L::CAMPFIRE, R::FOREST_OF_100_FLOWERS)) start(E::SOMETHINGS_COOKIN);
        } else if (n == E::THE_MERMAIDS_NECKLACE) {
            if (!is_checked(L::WHATS_UNDERWATER, R::HIDING_ROOM)) forget(E::MIGHTY_FISH_FOOD);
        } else if (n == E::WHERES_THE_BABY_MOUSE) {
            open(BACCUS_DOOR);
        } else if (n == E::THE_100_YEAR_OLD_WISE_MAN) {
            set_flag(0x09BCEC, 0x10);   // met the 100 Year Old Man
        }
    }

    /* Reports the end of the game, once. */
    void on_victory() {
        if (won) return;
        won = true;
        log("victory!");
        tombaap::send_goal_complete();
    }

    // ---------------- door.py / warp.py ----------------

    /* Opens a door. */
    void open(const Door& d) { set_flag(d.address, d.mask, true); }

    /* Tells whether the 100 Flowers forest is purified. */
    bool is_purified_forest_of_100_flowers() { return get_flag(A::PURIFICATION_FLAGS, 0x01); }

    /* Runs what has to happen when the player leaves a section. */
    void handle_leaving(Section left, Section to) {
        if (left == sec("FOREST_OF_ALL_BEGINNING_PART_1")) {
            // Put the blue apple back
            if (!is_checked(L::BITING_PLANT_FLOWER, R::FOREST_OF_ALL_BEGINNINGS)) set_flag(0x09BD00, 0x20, false);
        } else if (left == sec("WOBBLY_WHARF")) {
            // Put the barrel back
            if (get_event_state(E::WHERE_THE_BARREL_ROLLS) == UNDISCOVERED) set_flag(0x09BD1C, 0x40, false);
        } else if (left == sec("OLD_TREE_HILL")) {
            if (equals(to, sec("HAUNTED_MANSION_NORTH"))) on_haunted_mansion_irregular_entry();
        } else if (left == sec("MUSHROOM_FOREST")) {
            if (equals(to, sec("HAUNTED_MANSION_EAST"))) on_haunted_mansion_irregular_entry();
        }
        // HIDDEN_VILLAGE: the Python handler does nothing yet
    }

    // Save the Dwarves out of order (open world starts it at once): the 7
    // dwarves can all be rescued before Dwarf Language is learned. The game
    // then holds the counter at 8 instead of finishing the event, and the
    // language scene later sets it back to 1 (2026-12-10 user save), so it
    // can never be finished: the village stays in its pre-rescue state and
    // the events after it never start. Once all 7 are rescued (script vars
    // 0x1D..0x23), finish it as the game does when the language comes first:
    // event FF, village story var0 >= 6, var 0x13 = 4, language giver var8
    // = 2, var 0x37 = 2 (values from vanilla saves). Applied on room entry so
    // it never lands mid-scene; the village shows it from the next load.
    // The vanilla finish also starts A Lost Child (0x0E), A Man's Best
    // Friend (0x17, Baron the dog appears), What Is This? (0x18) and Healing
    // Herbs for Baron (0x56), and sets var 0x15: done for saves that missed it.
    // The game can run that finish a second time after A Lost Child is done
    // (out-of-order dwarves), writing "started" over the cleared A Lost Child
    // and What Is This? and village var0 7 back to 6 (2026-12-10 user save:
    // card save had 0x0E/0x18 = 01 with the child's scene vars at done). The
    // child never comes back, so the event and its checks are lost. Put them
    // back: A Lost Child when its scene vars say done (var 0x1C = 5, 0x24 = 3,
    // 0x25 = 6), What Is This? once The Civilization Machine is cleared (its
    // apworld rule; the user's earlier state had both cleared).
    void repair_refinished_dwarves() {
        // Also when its check was already sent: 2026-12-13 the child's var
        // 0x24 read 2, not 3, and talking to him softlocked.
        if (get_event_state(E::A_LOST_CHILD) == STARTED &&
            (is_cleared(E::A_LOST_CHILD) ||
             (rd8(0x09C228) == 5 && rd8(0x09C230) >= 2 && rd8(0x09C230) <= 3 && rd8(0x09C231) == 6))) {
            log("A Lost Child: scene done but event reset, clearing it again");
            clear(E::A_LOST_CHILD);
            if (rd8(0x09C20C) == 6) wr8(0x09C20C, 7);
        }
        if (get_event_state(E::WHAT_IS_THIS) == STARTED && rd8(A::EVENT_FLAGS + 0x4D) == CLEARED) {
            log("What Is This?: reset after The Civilization Machine, clearing it again");
            clear(E::WHAT_IS_THIS);
        }
    }

    /* Repairs a wrong value of the "Save the dwarves" event. */
    void repair_save_the_dwarves() {
        uint8_t dw = rd8(A::EVENT_FLAGS + 0x11);
        if (dw == CLEARED) {
            for (const char* e : { E::A_LOST_CHILD, E::A_MANS_BEST_FRIEND, E::WHAT_IS_THIS, E::HEALING_HERBS_FOR_BARON })
                if (get_event_state(e) == UNDISCOVERED) start(e);
            if (rd8(0x09C221) == 0) wr8(0x09C221, 1);
            repair_refinished_dwarves();
            return;
        }
        if (dw == UNDISCOVERED) return;
        for (uint32_t i = 0; i < 7; ++i)
            if (rd8(0x09C229 + i) != 1) return;
        log("Save the Dwarves: all dwarves rescued, finishing the event");
        if (get_event_state(E::BEGINNERS_DWARF_LANGUAGE) != CLEARED) clear(E::BEGINNERS_DWARF_LANGUAGE);
        clear(E::SAVE_THE_DWARVES);
        // Village step 6 = the child still lost, 7 = back home. Finishing the
        // dwarves again after A Lost Child must not put it back to 6: the game
        // restarts A Lost Child and the child softlocks (user, 2026-12-13).
        {
            const bool child_home = get_event_state(E::A_LOST_CHILD) == CLEARED || is_cleared(E::A_LOST_CHILD);
            const uint8_t step = child_home ? 7 : 6;
            if (rd8(0x09C20C) < step) wr8(0x09C20C, step);
        }
        if (rd8(0x09C213) < 4) wr8(0x09C213, 4);
        wr8(0x09C214, 2);
        if (rd8(0x09C243) == 0) wr8(0x09C243, 2);
        for (const char* e : { E::A_LOST_CHILD, E::A_MANS_BEST_FRIEND, E::WHAT_IS_THIS, E::HEALING_HERBS_FOR_BARON })
            if (get_event_state(e) == UNDISCOVERED) start(e);
        if (rd8(0x09C221) == 0) wr8(0x09C221, 1);
    }

    // We Need Power out of order (open world's Elevator gate clears The
    // Civilization Machine at the start): the game finishes We Need Power in
    // the Civilization Machine step (vanilla saves: 0x49 and 0x4D go FF
    // together, after the rusty door is bombed, and Let's Ride the Raft
    // starts), which then never comes - the event stays started after the
    // bomb (user, 2026-12-10). Once the rusty door is broken with the power
    // already on, finish it the same way.
    void finish_we_need_power() {
        if (rd8(A::EVENT_FLAGS + 0x66) != CLEARED || rd8(A::EVENT_FLAGS + 0x4D) != CLEARED) return;
        if (get_event_state(E::WE_NEED_POWER) == CLEARED) return;
        log("We Need Power: rusty door broken with the power on, finishing the event");
        clear(E::WE_NEED_POWER);
        // (after a forget queued by the rusty door handler too; the We Need Power
        // handler clears it again if its check was already sent)
        if (get_event_state(E::LETS_RIDE_THE_RAFT) != STARTED) start(E::LETS_RIDE_THE_RAFT);
    }

    // The Elder's scene at the Phoenix Mountain entrance (area 3, first
    // entry) finds A Stormy Pig Bag and then clears To Phoenix Mountain...
    // When that scene is cut short, 0x1D is found but 0x1A stays started,
    // and the scene never plays again (user, 2026-12-13). Finish it the
    // same way the Elder would.
    void finish_to_phoenix_mountain() {
        if (rd8(A::EVENT_FLAGS + 0x1D) == UNDISCOVERED) return;
        if (get_event_state(E::TO_PHOENIX_MOUNTAIN) == CLEARED) return;
        log("To Phoenix Mountain...: Elder's scene already played, clearing it");
        clear(E::TO_PHOENIX_MOUNTAIN);
    }

    // The Phoenix flies off for good with The Phoenix's Favorite. Done before
    // Phoenix Mountain (the nest reached through the Lava Caves), the caller
    // on top of Stormy Mountain still calls a Phoenix that never comes and
    // Tomba stays locked (user, 2026-12-13). In the game's order Phoenix
    // Mountain is cleared by then: clear it (its handler clears A Stormy Pig
    // Bag and opens the Baccus door), and the caller gives his later talk.
    void finish_phoenix_mountain() {
        if (rd8(A::EVENT_FLAGS + 0xAB) != CLEARED) return;
        if (get_event_state(E::PHOENIX_MOUNTAIN) == CLEARED) return;
        log("Phoenix Mountain: the Phoenix has already flown off, clearing it");
        clear(E::PHOENIX_MOUNTAIN);
    }

    // "The 1,000 Year Old Man?" (0x0B) is cleared by the old man with the eggs,
    // or (tomba_yom_fire.c) when he hands over his key. With Break the Magic
    // Egg already cleared another way (The Haunted Mansion beaten first, the
    // client clears it then) and his key already held from Archipelago, he
    // does neither and the event stays open for good (user, 2026-12-13). The
    // apworld's rule is Break the Magic Egg cleared: clear it then.
    void finish_the_1000_year_old_man() {
        if (get_event_state(E::BREAK_THE_MAGIC_EGG) != CLEARED) return;
        const uint8_t man = get_event_state(E::THE_1000_YEAR_OLD_MAN);
        if (man == CLEARED) return;
        if (man == UNDISCOVERED && get_event_state(E::A_DRINK_FOR_GROWNUPS) != CLEARED) return;
        log("The 1,000 Year Old Man?: Break the Magic Egg already cleared, clearing it");
        clear(E::THE_1000_YEAR_OLD_MAN);
    }

    // Checks the server never got. Two ways they went missing (user,
    // 2026-12-10, Big Keyhole, Unbreakable Wire, the medals...): a check made
    // while the connection was down is marked sent but goes nowhere
    // (send_locations does nothing when inactive), and the event watch only
    // sends on a change it sees. Each room entry sends the "Cleared" check and
    // rewards of every cleared event, and every check marked sent, that the
    // server does not list as checked (it ignores repeats).
    void resend_missing_checks() {
        std::set<int64_t> server;
        {
            std::lock_guard<std::mutex> lock{ g_mutex };
            server = g_server_checked;
        }
        std::vector<uint8_t> flags = rdblock(A::EVENT_FLAGS, 0xFF);
        std::vector<int64_t> fresh;   // never marked sent: through check_locations
        for (uint32_t id = 0; id < 0xFF; ++id) {
            if (flags[id] != CLEARED) continue;
            auto it = T().event_name_by_id.find((uint8_t)id);
            if (it == T().event_name_by_id.end()) continue;
            const std::string name = it->second;
            auto loc = T().location_by_name.find(Cleared(name));
            if (loc != T().location_by_name.end()) fresh.push_back(loc->second->id);
            auto rewards = T().rewards_by_event.find(name);
            if (rewards != T().rewards_by_event.end()) fresh.insert(fresh.end(), rewards->second.begin(), rewards->second.end());
        }
        size_t before = sent.size();
        check_locations(fresh);
        size_t again = 0;
        for (int64_t id : sent) {
            if (server.count(id)) continue;
            auto it = T().location_by_id.find(id);
            if (it == T().location_by_id.end() || !in_slot(*it->second)) continue;
            if (std::find(outgoing.begin(), outgoing.end(), id) == outgoing.end()) { outgoing.push_back(id); ++again; }
        }
        if (sent.size() != before || again)
            log("Checks the server is missing: " + std::to_string(sent.size() - before) + " new, " + std::to_string(again) + " sent again");
    }

    /* Runs what has to happen when the player enters a section. */
    void handle_entering(Section s, Section coming_from) {
        (void)coming_from;
        repair_save_the_dwarves();
        finish_we_need_power();
        finish_to_phoenix_mountain();
        finish_phoenix_mountain();
        finish_the_1000_year_old_man();
        resend_missing_checks();
        if (s == sec("CIVILIZATION_ROOM")) {
            on_haunted_mansion_irregular_entry();
            if (slot_bool("entrance_randomization")) clear(E::THE_CIVILIZATION_MACHINE);
        } else if (s == sec("THOUSAND_YEAR_OLD_MANS_ROOM")) {
            on_haunted_mansion_irregular_entry();
        } else if (s == sec("MASAKARI_RIVER")) {
            if (get_event_state(E::I_CANT_SWIM) != CLEARED) {
                if (const ItemRow* wings = item(I::CHARITY_WINGS)) give_item(wings);
            } else {
                drown_a_second_time_by_swimming();
            }
        } else if (s == sec("MASAKARI_RIVER_PURIFIED")) {
            if (get_event_state(E::I_CANT_SWIM) == CLEARED) drown_a_second_time_by_swimming();
        } else if (s == sec("FOREST_OF_100_FLOWERS_PART_1")) {
            if (!is_purified_forest_of_100_flowers()) return;
            check(L::HIDDEN_CHEST_FOREST_100_FLOWER_1, R::FOREST_OF_100_FLOWERS);
            check(L::HIDDEN_CHEST_FOREST_100_FLOWER_2, R::FOREST_OF_100_FLOWERS);
        } else if (s == sec("BOSS_FOREST_PIG") || s == sec("BOSS_HAUNTED_PIG") || s == sec("BOSS_JUNGLE_PIG") ||
                   s == sec("BOSS_LAVA_PIG") || s == sec("BOSS_MOUSE_PIG") || s == sec("BOSS_REAL_PIG") ||
                   s == sec("BOSS_STORM_PIG") || s == sec("BOSS_TRICK_PIG")) {
            clear(E::CLEAR_THE_FOG);   // bugged otherwise
        } else if (s == sec("Y_CROSSING")) {
            // Else it could be started in the Lumberjack Factory, which softlocks
            if (get_event_state(E::FOOD_FOR_FUEL) == UNDISCOVERED) start(E::FOOD_FOR_FUEL);
        } else if (s == sec("WOBBLY_WHARF") || s == sec("WATCH_TOWER")) {
            if (get_event_state(E::SAVE_THE_DWARVES) == UNDISCOVERED) start(E::SAVE_THE_DWARVES);
            if (get_event_state(E::BEGINNERS_DWARF_LANGUAGE) == UNDISCOVERED) start_beginner_dwarf_language();
        } else if (s == sec("FOREST_OF_ALL_BEGINNING_PART_1")) {
            if (get_event_state(E::THE_THIEFS_DOOR) == CLEARED) open(FOAB_UNDERGROUND_MAZE_DOOR);
        } else if (s == sec("TRICK_VILLAGE")) {
            if (get_event_state(E::I_CANT_SWIM) == UNDISCOVERED) {
                start(E::I_CANT_SWIM);
                wr8(0x09C227, 0x03);   // the fisherman leaves Ol' Pond
                check(L::DROWN, R::OL_POND);
            }
        } else if (s == sec("OL_POND") || s == sec("HUNDREDS_YEAR_OLD_MANS_HUT")) {
            clear(E::CLEAR_THE_FOG);
            wr8(0x09C212, 0x06);   // no second guide interaction
        }
    }

    // Only before Baccus Village's chain has begun: once A Drink for Grownups
    // is under way (the man rides on Tomba's back into the mansion, to the
    // Civilization Room's machine) the game loads the mansion itself, and
    // clearing the events here threw him off mid-way: the chain broke, and
    // with it the man outside the bar who puts out the Mouse Pig Bag chest.
    void on_haunted_mansion_irregular_entry() {
        if (get_event_state(E::A_DRINK_FOR_GROWNUPS) != UNDISCOVERED) return;
        clear(E::A_DRINK_FOR_GROWNUPS);   // the mansion won't load otherwise
        clear(E::ROAD_TO_BACCUS_LAKE);    // softlock at Baccus Lake
    }

    // ---------------- transition.py ----------------

    static constexpr int MAX_ENTRANCE = 0x1F;
    /* Tells whether an area and section exist. */
    static bool known_section(int64_t area, int64_t section) {
        for (const SectionRow& r : kSections)
            if (r.area == area && r.section == section) return true;
        return false;
    }

    /* Changes where a section's exits lead, for the entrance randomizer. */
    bool update_transitions(Section s) {
        // section key -> [(entrance id, (area, section, spawn))], in order
        std::vector<std::pair<std::string, std::vector<std::pair<int, std::array<uint8_t, 3>>>>> pairings;
        tombaap::json::Value given = slot_value("entrance_pairings");
        for (const auto& m : given.members) {
            std::vector<std::pair<int, std::array<uint8_t, 3>>> entrances;
            for (const auto& e : m.second.members) {
                if (e.second.items.size() < 3) continue;
                // From the server: only a door number a section can have, to a
                // section the game has, and no more than the table takes
                const int door = std::atoi(e.first.c_str());
                if (door < 0 || door > MAX_ENTRANCE || entrances.size() > MAX_ENTRANCE) continue;
                if (!known_section(e.second.items[0].as_int(-1), e.second.items[1].as_int(-1))) continue;
                entrances.push_back({ door,
                    { (uint8_t)e.second.items[0].as_int(), (uint8_t)e.second.items[1].as_int(),
                      (uint8_t)e.second.items[2].as_int() } });
            }
            pairings.emplace_back(m.first, std::move(entrances));
        }
        if (pairings.empty()) {
            // Out of the Mermaid's Singing Beach
            Section target = sec("MASAKARI_JUNGLE");
            uint8_t spawn = 0x01;
            if (slot_bool("fast_motocross_retry")) { target = sec("GARAGE"); spawn = 0x00; }
            pairings.push_back({ network_key(sec("THE_MERMAIDS_SINGING_BEACH")),
                                 { { 0x01, { target.area, target.section, spawn } } } });
        }

        // Entrance.compute_entrances_array
        uint32_t sections_array = rdp(0x07C54C + s.area * 4u);
        if (!is_address(sections_array)) return false;
        uint32_t entrances_array = rdp(sections_array + s.section * 4u);
        if (!is_address(entrances_array)) return false;

        uint32_t command = 0xAC00;
        std::string key = network_key(get_unpurified(s));
        for (const auto& p : pairings) {
            if (p.first != key) continue;
            for (const auto& e : p.second) {
                uint32_t entrance = entrances_array + 8u * (uint32_t)e.first + 4u;   // past the first 4 bytes
                wr32(command, entrance);
                wr8(command + 4, 0x02);   // fade to black and reset the camera
                wr8(command + 5, e.second[0]);
                wr8(command + 6, e.second[1]);
                wr8(command + 7, e.second[2]);
                command += 8;
            }
            break;
        }
        wr32(command, 0xFFFFFFFFu);
        set_command(Cmd::UPDATE_TRANSITION);
        return true;
    }

    // ---------------- inventory.py ----------------

    /* Number of different items in the inventory. */
    uint8_t get_inventory_counter() { return rd8(A::INVENTORY_COUNTER); }
    /* How many of an item the player has. */
    uint8_t get_item_amount(uint8_t game_id) { return rd8(A::INVENTORY_ITEM_AMOUNT + game_id); }
    /* Changes how many of an item the player has. */
    void set_item_amount(uint8_t game_id, int amount) {
        wr8(A::INVENTORY_ITEM_AMOUNT + game_id, (uint8_t)std::max(0, std::min(amount, 99)));
    }
    /* Changes the weapon in use. */
    void equip_weapon(uint8_t weapon) { wr8(A::TOMBA_WEAPON, weapon); }

    /* Queues an item to give. */
    void give_item(const ItemRow* it) {
        given_items.push_back(it);
        update_given_items();
    }
    /* Gives the next queued item. */
    void update_given_items() {
        if (!given_items.empty() && receive_item(given_items.front(), Origin{})) given_items.pop_front();
    }

    /* Notices changes in the inventory. */
    void update_inventory() {
        int new_size = get_inventory_counter();
        if (get_status() == GameState::TITLE) {
            inventory_stack_size = -1;
            return;
        }
        if (inventory_stack_size != new_size) {
            inventory_stack_size = new_size;
            on_inventory_updated();
        }
        update_given_items();
    }

    /* Runs when the inventory has changed. */
    void on_inventory_updated() {
        // The first guide interaction tells a new game
        if (rd8(0x09C212) != 0x00) return;
        if (!slot_bool("keep_blackjack")) {
            log("Removing starting Blackjack");
            if (const ItemRow* blackjack = item(I::BLACKJACK)) remove_item(blackjack);
            equip_weapon(Weapons::NOTHING);
        }
        on_new_game_start();
    }

    // True: the player has it now (or can never have it). False: try again.
    bool receive_item(const ItemRow* it, const Origin& origin) {
        GameState status = get_status();
        if (!is_playing(status)) return false;
        // Held while a dialog is open: items during the guide's opening
        // tutorial (each also taking the Blackjack away) froze new files
        if (status == GameState::DIALOGS) {
            if (!held_logged) { log("Holding received items while a dialog is open"); held_logged = true; }
            return false;
        }
        held_logged = false;

        if (it->game_id >= 0xA0) return receive_special(it, origin);

        uint8_t counter = get_inventory_counter();
        if (counter >= 0xFF) {
            log("Player has too much items: Cannot receive more items");
            return false;
        }
        std::vector<uint8_t> stack = rdblock(A::INVENTORY_STACK, INVENTORY_STACK_SIZE);
        bool has_already = std::find(stack.begin(), stack.begin() + counter, it->game_id) != stack.begin() + counter;
        bool display = false;
        int new_amount = 1;
        if (it->countable) {
            int current = get_item_amount(it->game_id);
            has_already = has_already || current > 0;
            // Python sets 1 here once 99 are held; kept at 99 instead
            new_amount = std::min(current + 1, ITEM_MAX_AMOUNT);
            display = true;
        }
        if (it->record_amount) set_item_amount(it->game_id, new_amount);

        if (!has_already) {
            // In front, the rest shifted along
            stack.insert(stack.begin(), it->game_id);
            stack.pop_back();
            if (counter != get_inventory_counter()) {
                log("Player inventory changed while adding the item, aborting...");
                return false;
            }
            wrblock(A::INVENTORY_STACK, stack);
            wr8(A::INVENTORY_COUNTER, (uint8_t)(counter + 1));
            display = true;
        }
        if (display) notify_acquired(it, origin);
        handle_pickup(it->name);
        return true;
    }

    /* Shows the message for a received item. */
    void notify_acquired(const ItemRow* it, const Origin& origin) {
        std::string message = std::string("Found ") + it->name;
        if (origin.from_server && origin.sender != tombaap::our_name()) {
            message = std::string("Received ") + it->name;
            if (!origin.sender.empty()) message += " from " + origin.sender;
        }
        log(message);
        print(message);
        play_sfx(SFX::ACQUIRED);
    }

    /* Takes an item out of the inventory. */
    void remove_item(const ItemRow* it, int amount = 1) {
        uint8_t counter = get_inventory_counter();
        std::vector<uint8_t> stack = rdblock(A::INVENTORY_STACK, INVENTORY_STACK_SIZE);
        int current = get_item_amount(it->game_id);
        int new_amount = std::max(current - amount, 0);
        if (new_amount != current) wr8(A::INVENTORY_ITEM_AMOUNT + it->game_id, (uint8_t)new_amount);
        if (new_amount != 0) return;
        bool found = false;
        for (uint32_t i = 0; i < counter; ++i) {
            if (stack[i] == it->game_id) {
                stack.erase(stack.begin() + i);
                counter--;
                found = true;
                break;
            }
        }
        // Not listed: write nothing back. This runs on every counter change
        // while 0x09C212 reads 0, loading a save included; writing back values
        // read a moment before over the freshly loaded ones left the counter
        // far short of the list (most of the item menu hidden).
        if (!found) return;
        if (counter + 1 != get_inventory_counter()) {
            log("Player inventory changed while removing the item, aborting...");
            return;
        }
        // del shortens the list; only its length is written back
        wrblock(A::INVENTORY_STACK, stack);
        wr8(A::INVENTORY_COUNTER, counter);
    }

    /* Gives the items that need more than adding them to the inventory. */
    bool receive_special(const ItemRow* it, const Origin& origin) {
        std::string n = it->name;
        if (n == I::ONE_UP) add_life();
        else if (n == I::MAX_VITALITY_1) add_vitality();
        else if (n == I::HEAL) heal();
        else if (n == I::LAUGH) wr8(A::TOMBA_STATE, 0x01);
        else if (n == I::CRY) wr8(A::TOMBA_STATE, 0x02);
        notify_acquired(it, origin);
        return true;
    }

    // ---------------- player.py ----------------

    /* Adds a life, up to 99. */
    void add_life() { wr8(A::LIVES, (uint8_t)std::min(rd8(A::LIVES) + 1, 99)); }
    /* Changes the vitality. */
    void set_pv(uint8_t amount) {
        wr8(A::PV_CURRENT_DISPLAY, amount);
        wr8(A::PV_CURRENT_REAL, amount);
        wr8(A::PV_CURRENT_COPY, amount);
    }
    /* Raises the maximum vitality. */
    void add_vitality() {
        uint8_t golden_bowl = rd8(A::GOLDEN_BOWL_STATUS);
        uint8_t pv_max = rd8(A::PV_MAX);
        if (golden_bowl == 0x00) {
            if (pv_max >= 0x08) wr8(A::PV_MAX_SURPLUS, (uint8_t)(rd8(A::PV_MAX_SURPLUS) + 1));
            else pv_max++;
        } else if (pv_max < 0x0F) {
            pv_max++;
        }
        wr8(A::PV_MAX, pv_max);
        set_pv(pv_max);
    }
    /* Fills the vitality. */
    void heal() {
        set_pv(rd8(A::PV_MAX));
        wr8(A::TOMBA_STATE, 0x00);
    }
    /* Raises a colour's experience to the maximum. */
    void set_max_xp(uint32_t level_address, uint32_t bar_address) {
        wr8(level_address, 0x09);
        wr8(bar_address, 0x3C);
    }

    /* Shares the player's death and applies those of others. */
    void update_deathlink() {
        if (!is_playing() || game_state_3() != 0x01) return;
        int current = rd8(A::LIVES);
        if (current < lives) {
            if (dying) dying = false;   // the death came from a DeathLink
            else if (tombaap::deathlink()) tombaap::send_death("The evil pigs won");
            if (slot_bool("god_mode")) add_life();
        }
        lives = current;
        bool pending;
        {
            std::lock_guard<std::mutex> lock{ g_mutex };
            pending = g_death_pending;
            g_death_pending = false;
        }
        if (pending) {
            wr8(A::KILL_SWITCH, 0x01);
            set_music(Music::DYING);
            dying = true;
        }
    }

    // ---------------- pickup.py ----------------

    /* Runs what has to happen when an item is picked up. */
    void handle_pickup(const std::string& n) {
        if (n == I::FLOWER_SEEDS) {
            if (get_event_state(E::FLOWER_SEEDS) == UNDISCOVERED) start(E::FLOWER_SEEDS);
        } else if (n == I::SEASHELL_NECKLACE) {
            if (get_event_state(E::THE_MERMAIDS_NECKLACE) == UNDISCOVERED) start(E::THE_MERMAIDS_NECKLACE);
        } else if (n == I::WEED_KILLER) {
            if (get_event_state(E::DEATH_FRUIT_JUICE) == UNDISCOVERED) start(E::DEATH_FRUIT_JUICE);
            check(L::DEATH_FRUIT_JUICE_STARTED, R::BACCUS_VILLAGE);
        } else if (n == I::YANS_LUNCH_BOX) {
            if (get_event_state(E::TAKE_OUT) == UNDISCOVERED) start(E::TAKE_OUT);
        } else if (n == I::GOLD_MEDAL) {
            clear(E::I_WANT_A_GOLD_MEDAL);
        } else if (n == I::SILVER_MEDAL) {
            clear(E::I_WANT_A_SILVER_MEDAL);
        } else if (n == I::BRONZE_MEDAL) {
            clear(E::I_WANT_A_BRONZE_MEDAL);
        } else if (n == I::BANANA_JUICE) {
            if (get_event_state(E::A_REFRESHING_DRINK) == UNDISCOVERED) start(E::A_REFRESHING_DRINK);
            check(L::MIXER, R::CLOCK_TOWER_ENGINE_ROOM);
        } else if (n == I::PSYCHIC_FISH) {
            clear(E::THE_5_GOLDEN_ITEMS);   // softlocked now
        } else if (n == I::RAFT) {
            check(L::BUILD_A_RAFT, R::LUMBERJACK_FACTORY);
        } else if (n == I::BUNK_FLOWER) {
            if (get_event_state(E::THE_PHOENIXS_FAVORITE) == UNDISCOVERED) start(E::THE_PHOENIXS_FAVORITE);
            if (const ItemRow* flower = item(I::BUNK_FLOWER))
                if (get_item_amount(flower->game_id) >= 5) clear(E::THE_PHOENIXS_FAVORITE);
        } else if (n == I::CHICK) {
            // No more than 4, else softlock
            if (const ItemRow* chick = item(I::CHICK))
                if (get_item_amount(chick->game_id) > 4) set_item_amount(chick->game_id, 4);
        } else if (n == I::JEWEL_OF_FIRE) {
            set_max_xp(A::XP_RED_LEVEL, A::XP_RED_BAR);
        } else if (n == I::JEWEL_OF_WATER) {
            set_max_xp(A::XP_BLUE_LEVEL, A::XP_BLUE_BAR);
        } else if (n == I::JEWEL_OF_WIND) {
            set_max_xp(A::XP_GREEN_LEVEL, A::XP_GREEN_BAR);
        } else if (n == I::BOMB) {
            if (get_event_state(E::BREAK_THE_RUSTY_DOOR) == UNDISCOVERED) start(E::BREAK_THE_RUSTY_DOOR);
        } else if (n == I::BUCKET) {
            if (rd32(0x09C215) == 0) wr8(0x09C215, 0x01);   // equipable
        } else if (n == I::WHAT_THE_THIEF_LOST) {
            check(L::WHAT_THE_THIEF_LOST, R::LAVA_CAVES_PURIFIED);   // else it can't be used
        }
    }

    // ---------------- found.py ----------------

    /* Looks for items picked up in the game. */
    void update_found_items() {
        if (!is_patched()) return;
        if (get_command(Cmd::POP_STACK)) return;   // not popped yet
        if (rd8(A::FOUND_ITEMS_STACK_SIZE) == 0) return;
        uint8_t game_id = rd8(A::FOUND_ITEMS_STACK + 4);
        auto it = T().item_by_game_id.find(game_id);
        if (it == T().item_by_game_id.end()) {
            // Python stops its loop on this; dropping it keeps the rest coming
            char buf[64];
            std::snprintf(buf, sizeof(buf), "Player got an unknown item game ID: %u", game_id);
            log(buf);
            set_command(Cmd::POP_STACK);
            return;
        }
        if (on_item_get(it->second)) set_command(Cmd::POP_STACK);
    }
    /* Decides whether a picked up item is given or sent. */
    bool on_item_get(const ItemRow* it) {
        if (it->behavior == BEHAVIOR_ORIGINAL) return receive_item(it, Origin{});
        if (it->behavior == BEHAVIOR_HANDLER) {
            if (std::string(it->name) == I::HEALING_MUSHROOM) {
                // A random reward: Healing Mushroom 8, Lunch Box 1
                const ItemRow* reward = item(std::uniform_int_distribution<int>(0, 8)(rng) < 8
                                             ? I::HEALING_MUSHROOM : I::LUNCH_BOX);
                if (reward) {
                    log(std::string("Random pickup: ") + reward->name);
                    give_item(reward);
                }
                return true;
            }
            return false;
        }
        return true;
    }

    // ---------------- client.py process_items_received ----------------

    /* Gives the items received from the server that the save does not have yet. */
    void process_items_received() {
        uint32_t index;
        if (!get_saved_index(index)) return;
        int64_t id;
        bool notify;
        Origin origin;
        origin.from_server = true;
        {
            std::lock_guard<std::mutex> lock{ g_mutex };
            if (index >= g_items.size()) return;
            id = g_items[index];
            notify = g_item_notify[index];
            auto s = g_item_sender.find(index);
            if (s != g_item_sender.end()) origin.sender = s->second;
        }
        // A new item's sender comes in its own message, just after it; give
        // it a moment (APCpp tells nothing for items it has already reported)
        if (notify && origin.sender.empty()) {
            if (sender_wait_index != index) { sender_wait_index = index; sender_wait_ticks = 0; }
            if (++sender_wait_ticks < 20) return;
        }
        auto it = T().item_by_id.find(id);
        if (it == T().item_by_id.end()) {
            log("Received an unknown item: ID is " + std::to_string(id));
        } else if (!receive_item(it->second, origin)) {
            return;
        }
        set_saved_index(index + 1);
    }

    // ---------------- message.py ----------------

    static constexpr uint32_t WFM_POPUP_PTR = 0x1F800398;
    static constexpr uint32_t POPUP_SLOT_1_STATUS = 0x0A39C2;
    static constexpr uint32_t POPUP_SLOT_2_STATUS = 0x0A39BA;
    static constexpr uint32_t POPUP_SIZES = 0x07D05C;
    static constexpr int CHARACTER_WIDTH = 0x08;

    /* Tells whether there is a text file at an address. */
    bool wfm_has_magic(uint32_t address) {
        return rd8(address) == 'W' && rd8(address + 1) == 'F' && rd8(address + 2) == 'M' && rd8(address + 3) == '3';
    }
    /* Finds the popup's text file in memory. */
    bool wfm_load() {
        wfm_address = rdp(WFM_POPUP_PTR) & 0x0FFFFFFFu;
        if (!wfm_has_magic(wfm_address)) return false;
        wfm_dialog_table_offset = rd16(wfm_address + 8);
        wfm_dialog_table = wfm_address + wfm_dialog_table_offset;
        return true;
    }
    /* Address of one text of the popup file. */
    uint32_t wfm_dialog_entry(uint32_t dialog_index) {
        return wfm_dialog_table + rd16(wfm_dialog_table + dialog_index);
    }
    /* Writes a message in the popup file. */
    void wfm_write_message(const Charmap& charmap, uint32_t address, const std::vector<uint32_t>& message) {
        uint16_t size = (uint16_t)((message.size() + 2) * CHARACTER_WIDTH);
        wr16(address, 0xFFFA);
        wr16(address + 2, size);
        wr16(address + 4, 0x001D);
        uint32_t index = 6;
        for (uint32_t c : message) {
            // A character without a glyph becomes a space
            auto it = charmap.find(c);
            if (it == charmap.end()) it = charmap.find(' ');
            if (it != charmap.end()) wr16(address + index, it->second);
            index += 2;
        }
        wr16(address + index, 0xFFFD);
        wr16(address + index + 2, 0xFFFE);
    }
    /* Tells whether a popup can be shown now. */
    bool has_free_slot() {
        // Both: every popup uses the same text entry, so rewriting it under a
        // shown popup changes its text and box
        return rd16(POPUP_SLOT_1_STATUS) == 0xFFFF && rd16(POPUP_SLOT_2_STATUS) == 0xFFFF;
    }
    // Put back the game text the last popup was written over, once it closed
    bool restore_borrowed() {
        if (!borrowed) return true;
        if ((rdp(WFM_POPUP_PTR) & 0x0FFFFFFFu) != borrowed_wfm || !wfm_has_magic(borrowed_wfm)) {
            borrowed = false;   // another text table: the bytes went with the old one
            return true;
        }
        if (!has_free_slot()) return false;
        wrblock(borrowed_entry, borrowed_original);
        borrowed = false;
        return true;
    }
    /* Logs why a message has to wait. */
    void waiting(const std::string& reason) {
        if (reason != wait_reason) {
            wait_reason = reason;
            if (!reason.empty())
                log("Popup waiting (" + std::to_string(wfm_queue.size()) + " queued): " + reason);
        }
    }

    /* Shows the queued messages. */
    void update_messages() {
        update_wfm();
        update_event();
    }
    /* Shows the next popup, and restores the text that the last one borrowed. */
    void update_wfm() {
        if (borrowed) restore_borrowed();
        if (wfm_queue.empty()) return;
        if (print_now(wfm_queue.front())) wfm_queue.pop_front();
    }
    /* Shows the next event title. */
    void update_event() {
        if (!is_playing()) return;
        if (event_queue.empty()) return;
        auto& front = event_queue.front();
        if (display_cube_message(front.first, front.second)) {
            if (front.second) set_music(Music::EVENT_CLEARED);
            else play_sfx(SFX::EVENT_STARTED);
            event_queue.pop_front();
        }
    }
    /* Queues an event title. */
    void print_event(const std::string& message, bool is_cleared) {
        event_queue.emplace_back(message, is_cleared);
        update_event();
    }
    // A popup is one line: a longer text (names come from the server, of any
    // length) goes in several, and never writes past the text it borrows
    static constexpr size_t POPUP_CHARS = 37, POPUP_LINES = 3;
    /* Queues a popup, split when it is too long. */
    void queue_popup(const std::string& message) {
        if (code_points(message).size() <= POPUP_CHARS) { wfm_queue.push_back(message); return; }
        size_t n = 0;
        for (const std::string& line : wrap(message, POPUP_CHARS))
            if (n++ < POPUP_LINES) wfm_queue.push_back(line);
    }
    /* Shows a popup as soon as it is possible. */
    void print(const std::string& message) {
        queue_popup(message);
        update_wfm();
    }

    /* Shows a popup now; false when it cannot be shown. */
    bool print_now(const std::string& text) {
        if (!is_playing()) { waiting("game not in play (menu, cutscene or loading)"); return false; }
        if (section.area == 0xFF) { waiting("area not known yet"); return false; }
        if (!wfm_load()) { waiting("popup text table (WFM) not found in memory"); return false; }
        if (!has_free_slot()) { waiting("popup slots busy"); return false; }
        waiting("");

        std::vector<uint32_t> message = code_points(text);
        // Used, Equipped, Acquired!, then one entry an item: item 0 is the 4th
        uint32_t entry = wfm_dialog_entry(3 * 2);
        size_t needed = 6 + message.size() * 2 + 4;
        char buf[96];
        std::snprintf(buf, sizeof(buf), "  [needs %zu bytes, entry 0x%06X, WFM 0x%06X]", needed, entry, wfm_address);
        log("Popup: " + text + buf);
        if (!restore_borrowed()) { waiting("popup slots busy"); return false; }

        Charmap charmap = font.get_charmap(wfm_address, section.area);
        borrowed_original = rdblock(entry, needed);
        borrowed_wfm = wfm_address;
        borrowed_entry = entry;
        borrowed = true;
        wfm_write_message(charmap, entry, message);

        // "Acquired!" is 12 characters wide; longer text widens the box
        int extra = std::max(0, (int)message.size() + 2 - 12) * CHARACTER_WIDTH;
        wr16(POPUP_SIZES, (uint16_t)extra);
        set_command(Cmd::SHOW_MESSAGE);
        return true;
    }

    // entity/event_entity.py display_cube_message
    bool display_cube_message(std::string message, bool is_cleared) {
        size_t char_count = message.size();
        if (char_count > MAX_EVENT_MESSAGE_SIZE) message = message.substr(0, MAX_EVENT_MESSAGE_SIZE);

        uint16_t slots = rd16(CHARACTER_SLOTS_COUNT);
        if (slots < char_count) return false;

        // Anything else being shown? (load_entities starts one entity in)
        for (uint32_t i = 1; i <= EVENT_CHAR_COUNT; ++i) {
            uint32_t a = EVENT_CHAR_ADDRESS + i * ENTITY_SIZE;
            if (rd16(a + 0x08) == EVENT_CUBE_TYPE && rd8(a) != 0x00) return false;
        }

        wr16(CHARACTER_SLOTS_COUNT, (uint16_t)(slots - char_count));
        uint32_t pointer = rdp(CHARACTER_SLOTS_ADDRESSES);
        wrp(CHARACTER_SLOTS_ADDRESSES, pointer + (uint32_t)char_count * 4u);
        std::vector<uint32_t> entities;
        for (size_t i = 0; i < char_count; ++i) entities.push_back(rdp(pointer + (uint32_t)i * 4u));

        uint32_t start_x = rd16(EVENT_CHAR_START_X_ADDRESS);
        uint32_t start_y = rd16(EVENT_CHAR_START_Y_ADDRESS);
        uint32_t handler_base = rdp(EVENT_CHAR_HANDLER_ARRAY_ADDRESS);
        uint32_t handler = handler_base + rd32(handler_base + 4);

        bool cleared_trigger = false;
        size_t index = 0;
        int target_y = -32;
        for (const std::string& line : wrap(message, MAX_EVENT_MESSAGE_LINE_SIZE)) {
            int width = 0;
            for (char c : line) width += c != ' ' ? LETTER_WIDTH : WHITESPACE_WIDTH;
            int target_x = -(width / 2) + (LETTER_WIDTH / 2);
            for (char c : line) {
                if (c == ' ') { target_x += WHITESPACE_WIDTH; continue; }
                uint32_t address = entities[index];
                std::vector<uint8_t> d(ENTITY_SIZE, 0);
                auto w16 = [&](size_t at, uint16_t v) { d[at] = (uint8_t)v; d[at + 1] = (uint8_t)(v >> 8); };
                auto w32 = [&](size_t at, uint32_t v) { w16(at, (uint16_t)v); w16(at + 2, (uint16_t)(v >> 16)); };
                d[0x00] = 0x01;                     // occupied
                d[0x02] = 0x01;                     // param 1
                d[0x03] = is_cleared ? 0x01 : 0x00; // param 2
                w16(0x08, EVENT_CUBE_TYPE);
                w32(0x10, start_x);
                w32(0x14, start_y);
                w32(0x20, 0x00000001);              // ttl
                w32(0x40, address + 0x10);
                w32(0x44, address + 0x18);
                w16(0xC4, (uint16_t)(int16_t)target_x);
                w16(0xC6, (uint16_t)(int16_t)target_y);
                d[0x0A] = 0x14;
                d[0x0C] = (uint8_t)index;
                d[0x0D] = 0x01;
                d[0x0F] = 0xA6;
                d[0x1C] = 0x88;
                d[0x2E] = 0x01;
                w32(0xA0, handler);
                d[0xBC] = event_glyph(c);
                d[0xC2] = 0x2F;                     // 0x2F00, big-endian
                d[0xC3] = 0x00;
                w16(0xC8, 0xFFD8);
                w32(0x30, start_x);
                w32(0x34, start_y);
                if (!cleared_trigger && is_cleared) {
                    w16(0xCE, 0x8000);
                    cleared_trigger = true;
                }
                wrblock(address, d);
                // the port's object pointers are native
                wrp(address + 0x40, address + 0x10);
                wrp(address + 0x44, address + 0x18);
                wrp(address + 0xA0, handler);
                target_x += LETTER_WIDTH;
                index++;
            }
            target_y += LETTER_HEIGHT;
        }
        return true;
    }

    // ---------------- the loop (client.py game_loop) ----------------

    unsigned tick = 0;

    /* Runs the periodic work, each part at its own pace. */
    void on_tick() {
        // Periodic handlers, in the Python client's order and about its pace
        // (one tick is 100 ms)
        if (tick % 10 == 0) patch_game();
        if (tick % 3 == 0) update_events();
        if (tick % 8 == 0) update_inventory();
        if (tick % 5 == 0) update_locations();
        if (tick % 5 == 0) update_butterflies();
        if (tick % 5 == 0) update_messages();
        if (tick % 8 == 0) update_deathlink();
        if (tick % 10 == 0) update_status();
        if (tick % 20 == 0) ensure_open_world();
        process_items_received();
        update_found_items();
        update_section();
        tick++;
    }
};

Game* g_game = nullptr;   // emulation thread only
unsigned g_frames = 0;
bool g_boot_seen = false;

// Python's on_connected refuses a world of another major version
int major_of(const std::string& v) { return std::atoi(v.c_str()); }

}   // namespace

/* Names of the settings to ask the server for. */
std::vector<std::string> slot_data_keys() {
    return {
        "bell_warp", "keep_blackjack", "emulator", "optional_randomized",
        "bonus_chests_randomized", "cleared_event_rewards", "chick_amount", "chicks_required", "leaf_butterflies_randomized", "leaf_butterflies_required", "leaf_butterfly_spawn_chance", "bunk_flowers_required",
        "deathlink", "god_mode", "entrance_randomization", "fast_motocross_retry",
        "world_version", "entrance_pairings",
        "open_world", "open_world_cleared_events", "open_world_started_events", "open_world_pants", "open_world_abilities", "open_world_purified",
        "start_with_baron", "warp_indoors", "archipelago_sprites", "item_sprites",
        // read by nothing here (the parasol comes as a starting item), but listed
        // so APCpp does not warn about an unmapped key
        "start_with_parasol",
    };
}

/* Forgets everything about the current seed. */
void reset_session() {
    std::lock_guard<std::mutex> lock{ g_mutex };
    g_slot_data.clear();
    g_items.clear();
    g_item_notify.clear();
    g_item_sender.clear();
    g_server_checked.clear();
    g_sent_messages.clear();
    g_death_pending = false;
    g_session++;
}

// Takes the connection's events. Runs from summary() on the launcher thread
// until the game starts, then once per VBlank.
static void drain_events() {
    bool version_mismatch = false;
    std::string generated_version;
    tombaap::Event e;
    while (tombaap::poll_event(e)) {
        std::lock_guard<std::mutex> lock{ g_mutex };
        switch (e.type) {
            case tombaap::EventType::ResetItems:
                g_items.clear();
                g_item_notify.clear();
                break;
            case tombaap::EventType::ItemReceived:
                if (e.index == g_items.size()) {
                    g_items.push_back(e.id);
                    g_item_notify.push_back(e.notify);
                }
                break;
            case tombaap::EventType::LocationChecked:
                g_server_checked.insert(e.id);
                break;
            case tombaap::EventType::SlotData:
                g_slot_data[e.key] = e.value;
                if (e.key == "world_version") {
                    generated_version = tombaap::json::parse(e.value).string;
                    if (major_of(generated_version) != major_of(kWorldVersion)) version_mismatch = true;
                }
                break;
            case tombaap::EventType::DeathReceived:
                g_death_pending = true;
                g_death_from = e.key;
                log("DeathLink: received from " + (e.key.empty() ? std::string("someone") : e.key) +
                    (e.value.empty() ? std::string() : " (" + e.value + ")"));
                break;
        }
    }
    std::string me = tombaap::our_name();
    tombaap::Message m;
    while (tombaap::poll_message(m)) {
        log(m.text);
        std::lock_guard<std::mutex> lock{ g_mutex };
        if (m.item_recv && m.has_index) g_item_sender[m.index] = m.sender;
        // client.py on_print_json_intercepted: our items for others
        if (m.item_send && m.sender == me && m.receiver != me) {
            g_sent_messages.push_back(m.item.empty() ? "Sent to " + m.receiver
                                                     : "Sent " + m.item + " to " + m.receiver);
        }
    }
    if (version_mismatch) {
        log(std::string("The game was generated with Tomba world ") + generated_version +
            ", which this build (" + kWorldVersion + ") can't play. Disconnecting.");
        tombaap::disconnect();
        reset_session();
    }
}

/* Once per frame: takes the server's events and runs the game side. */
void on_vblank() {
    // Every frame, so a refusal is seen and a room generated as "Tomba!"
    // (before the rename) gets its second try without anyone looking.
    (void)tombaap::status();
    drain_events();
    if (!psx_mod_game_started()) return;

    bool ready;
    uint64_t session;
    {
        std::lock_guard<std::mutex> lock{ g_mutex };
        ready = g_slot_data.count("world_version") != 0;
        session = g_session;
    }
    if (!ready || tombaap::status() != tombaap::Status::Authenticated) return;

    if (g_game == nullptr || g_game->session != session) {
        delete g_game;
        g_game = new Game();
        g_game->session = session;
    }
    Game& game = *g_game;

    // Only once the game has reached its title screen or a game: until then
    // RAM may hold whatever the boot left there
    if (!g_boot_seen) {
        GameState s = game.get_status();
        uint8_t s1 = rd8(A::GAME_STATE_1);
        if (s1 >= 0x01 && s1 <= 0x04 && (s == GameState::TITLE || game.has_game_in_progress())) {
            g_boot_seen = true;
        } else {
            return;
        }
    }

    {
        std::lock_guard<std::mutex> lock{ g_mutex };
        // client.on_connected: the server's checked locations count as sent
        game.sent.insert(g_server_checked.begin(), g_server_checked.end());
        while (!g_sent_messages.empty()) {
            game.queue_popup(g_sent_messages.front());
            g_sent_messages.pop_front();
        }
    }

    // Warp rules from the YAML (the Warp Anywhere mod does the indoor part
    // when it is on); only the item menu needs them. Starting with Baron,
    // he flies from the start instead of after A Drink for Grownups and
    // Road to Baccus Lake.
    if (rd8(A::GAME_STATE_3) == 0x03) {
        unsigned flags = (slot_bool("warp_indoors") ? 1u : 0u) | (slot_bool("start_with_baron") ? 2u : 0u);
        if (flags) tomba_warp_rules_apply(flags);
    }

    if (++g_frames % 6 == 0) game.on_tick();

    // Bunk Flowers the Phoenix needs (YAML bunk_flowers_required, 0-5): the
    // game's checks are in area code, so look again twice a second.
    if (g_frames % 30 == 0 && psx_mod_game_started()) {
        int64_t flowers = slot_value("bunk_flowers_required").as_int(5);
        if (flowers >= 0 && flowers < 5) tomba_bunk_flowers_apply((unsigned)flowers);
        int64_t chicks = slot_value("chicks_required").as_int(4);
        if (chicks >= 0) tomba_chicks_apply(chicks < 4 ? (unsigned)chicks : 4u);   // hooked at the old man's check
        {   // the tree's Bomb stays while its check is missing (tomba_jungle.c)
            const LocationRow* r = game.location(get_name("Coconut Tree", R::MASAKARI_JUNGLE));
            tomba_coconut_apply(r && game.is_missing(*r));
        }
    }

    // Archipelago sprites: once a session, when the slot data has them
    static uint64_t sprites_session = ~0ull;
    static bool sprites_done = false;
    if (g_frames % 60 == 0) {
        if (sprites_session != g_session) {
            sprites_session = g_session;
            sprites_done = false;
            tomba_ap_sprites_set(nullptr, nullptr, nullptr, nullptr, 0);
        }
        bool have_sprites;
        {
            std::lock_guard<std::mutex> lock{ g_mutex };
            have_sprites = g_slot_data.count("item_sprites") != 0;
        }
        if (!sprites_done && slot_bool("world_version") && (have_sprites || !slot_bool("archipelago_sprites"))) {
            sprites_done = true;
            std::vector<uint32_t> addresses;
            std::vector<uint8_t> masks, vanilla;
            std::vector<uint16_t> shows;
            if (slot_bool("archipelago_sprites")) {
                for (const tombaap::json::Value& row : slot_value("item_sprites").items) {
                    if (row.items.size() < 3) continue;
                    auto it = T().location_by_id.find(row.items[0].as_int(-1));
                    if (it == T().location_by_id.end() || !it->second->at_address) continue;
                    addresses.push_back(it->second->at_address);
                    masks.push_back(it->second->at_mask);
                    shows.push_back((uint16_t)row.items[1].as_int(0x100));
                    vanilla.push_back((uint8_t)row.items[2].as_int(0));
                }
            }
            tomba_ap_sprites_set(addresses.data(), masks.data(), shows.data(), vanilla.data(),
                                 (unsigned)addresses.size());
            log("Archipelago sprites: " + std::to_string(addresses.size()) + " pickups");
        }
    }

    if (!game.outgoing.empty()) {
        tombaap::send_locations(game.outgoing);
        game.outgoing.clear();
    }
}

/* One line about the session, for the launcher. */
std::string summary() {
    if (!psx_mod_game_started()) drain_events();
    std::lock_guard<std::mutex> lock{ g_mutex };
    char buf[96];
    std::snprintf(buf, sizeof(buf), "%zu items received, %zu locations checked",
                  g_items.size(), g_server_checked.size());
    return buf;
}
}

/* For the Event Helper (C): the entrance randomizer's door pairings of the
 * connected slot, 5 bytes a door: from area, from section, entrance id, to
 * area, to section. Returns how many were written (0 when not connected or
 * the doors are not randomized). Any thread. */
extern "C" int tomba_ap_door_pairings(uint8_t* out, int cap) {
    tombaap::json::Value given = tomba_ap_game::slot_value("entrance_pairings");
    int n = 0;
    for (const auto& m : given.members) {
        unsigned area = 0, section = 0;
        if (std::sscanf(m.first.c_str(), "0x%x-0x%x", &area, &section) != 2) continue;
        for (const auto& e : m.second.members) {
            if (n >= cap || e.second.items.size() < 3) continue;
            uint8_t* o = out + n * 5;
            o[0] = (uint8_t)area;
            o[1] = (uint8_t)section;
            o[2] = (uint8_t)std::atoi(e.first.c_str());
            o[3] = (uint8_t)e.second.items[0].as_int();
            o[4] = (uint8_t)e.second.items[1].as_int();
            ++n;
        }
    }
    return n;
}

/* For the Event Helper: Bunk Flowers the slot's Phoenix needs (5 when not
 * connected or not set), see tomba_bunk_flowers.c. Any thread. */
extern "C" int tomba_ap_bunk_flowers_required(void) {
    int64_t n = tomba_ap_game::slot_value("bunk_flowers_required").as_int(5);
    return n >= 0 && n <= 5 ? (int)n : 5;
}

/* For the Event Helper: Chicks the slot's 100 Year Old Man needs (4 when
 * not connected or not set), see tomba_chicks.c. Any thread. */
extern "C" int tomba_ap_chicks_required(void) {
    int64_t n = tomba_ap_game::slot_value("chicks_required").as_int(4);
    return n >= 0 && n <= 4 ? (int)n : 4;
}

/* For the Event Helper (C): the event ids the client set when the new game
 * started (open world's gates, the entrance randomizer's forced events), so
 * a flag set there is not taken as Tomba having been where the event is.
 * Returns how many were written (0 when not connected). Any thread. */
extern "C" int tomba_ap_forced_events(uint8_t* out, int cap) {
    using namespace tomba_ap_game;
    int n = 0;
    auto add = [&](int64_t id) {
        if (id >= 0 && id <= 0xFF && n < cap) out[n++] = (uint8_t)id;
    };
    if (slot_bool("open_world")) {
        for (const char* key : { "open_world_cleared_events", "open_world_started_events" })
            for (const tombaap::json::Value& v : slot_value(key).items) add(v.as_int(-1));
    }
    if (slot_bool("entrance_randomization"))
        for (int id : { 0x02, 0x31, 0x32 }) add(id);   // Clear the Fog, A Drink for Grownups, Road to Baccus Lake
    return n;
}


/* For the Check Tracker: the slot's locations the server has checked, as bits
 * by location id (bit id&7 of bits[id>>3]). Returns -1 with no slot connected
 * (the tracker then goes by the game's own collected flags), else how many
 * ids were set. Any thread. */
extern "C" int tomba_ap_checked_locations(uint8_t* bits, int nbits) {
    using namespace tomba_ap_game;
    if (slot_value("world_version").string.empty()) return -1;
    std::memset(bits, 0, (size_t)(nbits + 7) / 8);
    int n = 0;
    std::lock_guard<std::mutex> lock{ g_mutex };
    for (int64_t id : g_server_checked)
        if (id >= 0 && id < nbits) {
            bits[id >> 3] |= (uint8_t)(1u << (id & 7));
            ++n;
        }
    return n;
}

/* For the Check Tracker: 1 when the slot's bonus chests are locations, 0 when
 * not, -1 with no slot connected. Any thread. */
extern "C" int tomba_ap_bonus_chests_randomized(void) {
    using namespace tomba_ap_game;
    if (slot_value("world_version").string.empty()) return -1;
    return slot_bool("bonus_chests_randomized") ? 1 : 0;
}

/* For the Check Tracker: whether the slot's Leaf Butterflies are checks (1
 * when not connected or not set), and how many the hand-in needs (29). */
extern "C" int tomba_ap_butterflies_randomized(void) {
    return tomba_ap_game::slot_value("leaf_butterflies_randomized").as_int(1) != 0;
}
/* How many leaf butterflies the seed asks for, for the game's C code. */
extern "C" int tomba_ap_butterflies_required(void) {
    int64_t n = tomba_ap_game::slot_value("leaf_butterflies_required").as_int(29);
    return n >= 0 && n <= 29 ? (int)n : 29;
}

/* For tomba_butterflies.c: the slot's Leaf Butterfly spawn chance (0 vanilla,
 * 1 one in 4, 2 one in 2, 3 always; 0 when not connected). Any thread. */
extern "C" int tomba_ap_butterfly_spawn_chance(void) {
    int64_t n = tomba_ap_game::slot_value("leaf_butterfly_spawn_chance").as_int(0);
    return n >= 0 && n <= 3 ? (int)n : 0;
}

/* For the Offline Randomizer (tomba_offline_rando.cpp): the Tomba world
 * version this build plays, sent as its slot data's world_version. */
extern "C" const char* tomba_ap_world_version(void) {
    return tomba_ap_game::kWorldVersion;
}
