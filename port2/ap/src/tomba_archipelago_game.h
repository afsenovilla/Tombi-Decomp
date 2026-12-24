#ifndef TOMBA_ARCHIPELAGO_GAME_H
#define TOMBA_ARCHIPELAGO_GAME_H

// The game side of Archipelago: what the server's events do to Tomba's RAM,
// and which of the game's checks go back to the server. A port of the TombaAP
// Python client's handlers (D:/Games/TombaAP tomba/client), run in-process
// once per guest VBlank instead of over an emulator connection.

#include <string>
#include <vector>

namespace tomba_ap_game {
    // The slot_data keys the apworld sends (world.py fill_slot_data).
    std::vector<std::string> slot_data_keys();
    // A new connection is starting: forget the last one's state.
    void reset_session();
    // Once per guest VBlank, on the emulation thread.
    void on_vblank();
    // One short line for the launcher panel ("12 items received").
    std::string summary();
}

#endif
