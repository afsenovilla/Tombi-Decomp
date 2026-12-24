#ifndef TOMBA_ARCHIPELAGO_CLIENT_H
#define TOMBA_ARCHIPELAGO_CLIENT_H

// The connection to an Archipelago server, through APCpp
// (https://github.com/N00byKing/APCpp), as in Quest64-Recomp. Nothing else in
// the game talks to APCpp or the network: TLS and WebSockets are APCpp's, never
// ours. tomba_archipelago.cpp drives this and keeps all of the game's rules.
//
// Threads: APCpp runs its own network thread and calls back on it. Those
// callbacks only put events into a locked queue here, and the game takes them
// out with poll_event(). APCpp's own message queue has no lock, so it is only
// ever read from inside those callbacks, on APCpp's thread, and copied into a
// locked queue of our own for poll_message(). Whatever can be sent from inside
// a callback is (the DeathLink tag, the drain echo); checks, the goal and
// deaths are sent from the game's thread, as every APCpp game does, once a
// frame at most.

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace tombaap {
    enum class Status { Idle, Disconnected, Connected, Authenticated, Refused };

    struct ConnectInfo {
        std::string address;    // host:port; a ws:// or wss:// prefix is dropped
        std::string slot;
        std::string password;   // may be empty; never logged
        // The slot_data keys to hand back as SlotData events.
        std::vector<std::string> slot_data_keys;
    };

    enum class EventType {
        ResetItems,         // the server is about to send the whole item list again
        ItemReceived,       // item `id` is at `index` in the server's list
        LocationChecked,    // the server says location `id` is checked
        SlotData,           // slot_data[key] = value, as JSON text
        DeathReceived,      // a DeathLink death: key = who, value = cause (may be empty)
    };

    struct Event {
        EventType type = EventType::ResetItems;
        int64_t id = 0;
        uint32_t index = 0;     // ItemReceived: counted from the last ResetItems
        bool notify = false;    // ItemReceived: new to this slot, worth a notice
        std::string key;        // SlotData
        std::string value;      // SlotData
    };

    struct Message {
        bool item_send = false;     // an item changing hands (ours or others')
        bool item_recv = false;     // an item arriving for us ("Received X from Y")
        std::string text;
        std::string item;           // what, named in its own game
        std::string sender;         // who found it
        std::string receiver;       // item_send: who it is for
        // item_recv: the item's index in the server's list (as in Event), when
        // known. APCpp reports the item and its message separately; this pairs
        // them, so the game can say who sent it.
        bool has_index = false;
        uint32_t index = 0;
    };

    // Where APCpp's own log lines go. Set before connect().
    void set_log(std::function<void(const std::string&)> log);

    bool connect(const ConnectInfo& info);
    void disconnect();
    Status status();
    int our_slot();
    // The slot name connected with (what other clients see as the source of
    // our DeathLinks and the sender of our items).
    std::string our_name();

    void send_locations(const std::vector<int64_t>& location_ids);
    void send_goal_complete();
    // DeathLink. Tomba's slot_data calls the option "deathlink", which APCpp's
    // own DeathLink support does not read, so it is done here over APCpp's
    // Bounce calls: a slot with deathlink on gets the connection tagged (from
    // APCpp's thread, as the slot_data arrives), after which deaths arrive as
    // DeathReceived events and send_death() sends one.
    bool deathlink();
    void send_death(const std::string& cause);

    bool poll_event(Event& out);
    bool poll_message(Message& out);

    // An offline stand-in for the server (the Offline Randomizer mod,
    // tomba_offline_rando.cpp): while one is set and APCpp is not running,
    // status(), send_locations(), send_goal_complete() and our_name() are
    // its, and its events and messages go through the same queues the game
    // side reads, so the game side cannot tell it from a real room.
    struct OfflineServer {
        Status (*status)();
        void (*send_locations)(const std::vector<int64_t>& location_ids);
        void (*send_goal_complete)();
        const char* name;
    };
    // nullptr ends it. Ignored while APCpp is running.
    void set_offline(const OfflineServer* server);
    bool offline_active();
    void offline_push_event(Event e);
    void offline_push_message(Message m);
}

#endif
