/* tombi_ap.dll / libtombi_ap.so: the Tomba! Recomp edition's Archipelago client and Solo Randomizer for the native
 * port. The game (runtime/fuzzy_ap.c) loads this only with --archipelago, --solo-randomizer or --check-tracker, and calls
 * tombi_ap_init once with its host table, then the returned api's vblank once a vblank.
 *
 * Archipelago: the connection is APCpp's (libAPCpp, LGPL-2.1, its own DLL): TLS and WebSockets are never ours.
 * Server, slot and password come from TOMBA_AP_SERVER / TOMBA_AP_SLOT / TOMBA_AP_PASSWORD (the launcher sets them
 * in the game's environment, never on its command line, and saves nothing).
 *
 * Solo Randomizer: mode "solo" plays seeds the way the recomp does (solo_randomizer.ini in the game folder, which
 * the launcher's Randomizer page writes; the seed and options of a save live in the save). */
#include "tombi_ap.h"
#include "tombi_ap_shim.h"
#include "tomba_archipelago_client.h"
#include "tomba_archipelago_game.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <string>

#if defined(_WIN32)
#define TOMBI_EXPORT extern "C" __declspec(dllexport)
#else
#define TOMBI_EXPORT extern "C" __attribute__((visibility("default")))
#endif

static const tombi_ap_host* H = nullptr;

// ---- the recomp's mod API, on the host table
extern "C" uint8_t psx_mod_read_byte(uint32_t a) { return H->read8(a); }
/* Writes a byte of the game's memory through the host. */
extern "C" void psx_mod_write_byte(uint32_t a, uint8_t v) { H->write8(a, v); }
/* Reads a 32-bit number of the game's memory through the host. */
extern "C" uint32_t psx_mod_read_word(uint32_t a) {
    return (uint32_t)H->read8(a) | (uint32_t)H->read8(a + 1) << 8 | (uint32_t)H->read8(a + 2) << 16 |
           (uint32_t)H->read8(a + 3) << 24;
}
/* Tells whether the game is running. */
extern "C" int psx_mod_game_started(void) { return H->game_started(); }
/* Reads a pointer of the game's memory as a console address. */
uint32_t tombi_read_ptr(uint32_t a) { return H->read_ptr(a); }
/* Writes a pointer in the game's memory from a console address. */
void tombi_write_ptr(uint32_t a, uint32_t retail) { H->write_ptr(a, retail); }
/* Tells whether the randomizer's game changes are on. */
int tombi_host_patched(void) { return H->patched(); }
/* Turns on the randomizer's game changes. */
void tombi_host_set_patched(void) { H->set_patched(); }
/* Turns the clear fog change on or off. */
void tombi_host_fog(int on) { H->set_clear_fog(on); }
/* Reads a file of the disc through the host. */
unsigned char* tombi_read_file(const char* path, unsigned* size) { return H->read_file ? H->read_file(path, size) : nullptr; }
/* Frees a file read by tombi_read_file. */
void tombi_free_file(void* p) { if (p && H->free_file) H->free_file(p); }
/* Folder for the randomizer's files. */
std::filesystem::path tombi_data_dir(void) {
    const char* d = std::getenv("TOMBI_DATA_DIR");   // the launcher's game folder
    std::error_code ec;
    if (d && *d) return std::filesystem::path(d);
    return std::filesystem::current_path(ec);
}
/* Milliseconds of a steady clock. */
uint64_t tombi_ticks_ms(void) {
    return (uint64_t)std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch()).count();
}

// ---- the option hooks game.cpp calls (the game's runtime/fuzzy_ap.c)
extern "C" void tomba_warp_rules_apply(unsigned flags) { H->warp_rules_apply(flags); }
/* Sets how many bunk flowers the seed asks for. */
extern "C" void tomba_bunk_flowers_apply(unsigned required) { H->bunk_flowers_apply(required); }
/* Sets how many chicks the seed asks for. */
extern "C" void tomba_chicks_apply(unsigned required) { H->chicks_apply(required); }
/* Says whether the coconut is still missing. */
extern "C" void tomba_coconut_apply(int missing) { H->coconut_apply(missing); }
/* Gives the game the list of chests and items to mark. */
extern "C" void tomba_ap_sprites_set(const uint32_t* addresses, const uint8_t* masks, const uint16_t* shows,
                                     const uint8_t* vanilla, unsigned count) {
    H->sprites_set(addresses, masks, shows, vanilla, count);
}

// exported by tomba_archipelago_game.cpp
extern "C" int tomba_ap_door_pairings(uint8_t* out, int cap);
extern "C" int tomba_ap_bunk_flowers_required(void);
extern "C" int tomba_ap_chicks_required(void);
extern "C" int tomba_ap_forced_events(uint8_t* out, int cap);
extern "C" int tomba_ap_checked_locations(uint8_t* bits, int nbits);
extern "C" int tomba_ap_bonus_chests_randomized(void);
extern "C" int tomba_ap_butterflies_randomized(void);
extern "C" int tomba_ap_butterflies_required(void);
extern "C" int tomba_ap_butterfly_spawn_chance(void);

// tombi_tracker.cpp
void tombi_tracker_vblank(void);
int tombi_tracker_list(unsigned flags, tombi_tracker_line* out, int cap, int* done, int* total);
int tombi_tracker_details(int32_t id, tombi_tracker_line* out, int cap);
int tombi_tracker_here(void);

// tomba_offline_rando.cpp
void tombi_solo_activate(void);
void tombi_solo_vblank(void);

namespace {
bool g_ap = false, g_solo = false;
std::atomic<bool> g_feature_active{ false };

/* Writes a log line through the host. */
void log_line(const std::string& line) {
    std::string s = "archipelago: " + line;
    if (H && H->log) H->log(s.c_str());
    else { std::fprintf(stdout, "%s\n", s.c_str()); std::fflush(stdout); }
}

/* Connects with the server and slot given in environment variables. */
void connect_from_env() {
    const char* server = std::getenv("TOMBA_AP_SERVER");
    const char* slot = std::getenv("TOMBA_AP_SLOT");
    const char* password = std::getenv("TOMBA_AP_PASSWORD");
    if (!server || !*server || !slot || !*slot) {
        log_line("no server or slot given (TOMBA_AP_SERVER / TOMBA_AP_SLOT): not connecting");
        return;
    }
    tombaap::ConnectInfo info;
    info.address = server;
    info.slot = slot;
    info.password = password ? password : "";
    info.slot_data_keys = tomba_ap_game::slot_data_keys();
    tomba_ap_game::reset_session();
    log_line("Connecting to " + info.address + " as " + info.slot + "...");
    if (!tombaap::connect(info)) log_line("Could not start the connection.");
}

/* Once per frame: runs the tracker and the client; an error turns them off. */
void api_vblank(void) {
    static bool failed = false;
    if (failed) return;
    try {   // no C++ exception may reach the game's C (a server's data can be anything)
        tombi_tracker_vblank();                  // every mode: where Tomba has been
        if (g_solo) tombi_solo_vblank();          // runs the client itself while the Archipelago mode is off
        if (g_ap) tomba_ap_game::on_vblank();
    } catch (const std::exception& e) {
        failed = true;
        log_line(std::string("stopped: ") + e.what());
    }
}

/* Tells whether there is a session. */
int api_active(void) {
    tombaap::Status s = tombaap::status();
    return s != tombaap::Status::Idle && s != tombaap::Status::Refused;
}

/* State of the session as text. */
const char* api_status(void) {
    static std::string line;
    switch (tombaap::status()) {
        case tombaap::Status::Idle: line = "not connected"; break;
        case tombaap::Status::Disconnected: line = "connecting..."; break;
        case tombaap::Status::Connected: line = "joining..."; break;
        case tombaap::Status::Authenticated: line = "connected: " + tomba_ap_game::summary(); break;
        case tombaap::Status::Refused: line = "refused"; break;
    }
    return line.c_str();
}

/* Closes the session. */
void api_stop(void) {
    try { tombaap::disconnect(); } catch (const std::exception&) {}
}

const tombi_ap_api kApi = {
    TOMBI_AP_VERSION, api_vblank, api_active, api_status,
    tomba_ap_door_pairings, tomba_ap_bunk_flowers_required, tomba_ap_chicks_required, tomba_ap_forced_events,
    tomba_ap_checked_locations, tomba_ap_bonus_chests_randomized, tomba_ap_butterflies_randomized,
    tomba_ap_butterflies_required, tomba_ap_butterfly_spawn_chance,
    tombi_tracker_list, tombi_tracker_details, tombi_tracker_here,
    api_stop,
};
}   // namespace

/* the recomp's client entry points the Solo Randomizer calls */
extern "C" void tomba_ap_client_start(void) {}
/* Runs the game side when the network client is not running. */
extern "C" void tomba_ap_client_vblank_if_off(void) {
    if (!g_ap) tomba_ap_game::on_vblank();
}
/* Tells whether the Archipelago changes are active. */
extern "C" int tomba_ap_feature_active(void) { return g_feature_active ? 1 : 0; }
/* Tells whether there is a session. */
extern "C" int tomba_ap_active(void) { return api_active(); }

/* Entry of the library: receives the host's functions and returns its own. */
TOMBI_EXPORT const tombi_ap_api* tombi_ap_init(const tombi_ap_host* host, const char* mode) {
    if (!host || host->version != TOMBI_AP_VERSION) return nullptr;
    H = host;
    tombaap::set_log(log_line);
    std::string m = mode ? mode : "";
    if (m == "archipelago") {
        g_ap = true;
        g_feature_active = true;
        connect_from_env();
    } else if (m == "solo") {
        g_solo = true;
        tombi_solo_activate();
    } else if (m == "tracker") {
        // the Check Tracker only: nothing is patched, nothing connects
    } else {
        log_line("unknown mode " + m);
        return nullptr;
    }
    return &kApi;
}
