#include "tomba_archipelago_client.h"
#include "tomba_archipelago_json.h"

// By its path, so no other "Archipelago.h" on the include path can stand in.
#include "Archipelago.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <deque>
#include <exception>
#include <mutex>
#include <set>

namespace tombaap {
namespace {
    // The apworld's game name (tools/archipelago/tomba_recomp/constants.py)
    // first. It was "Tomba!" until ap-1.0.0's rename, the same name as T4g1's
    // BizHawk world, so a room generated before then refuses the new name and
    // the client tries again with the old one.
    constexpr const char* game_names[] = { "Tomba! Recomp", "Tomba!" };
    constexpr size_t game_name_count = sizeof(game_names) / sizeof(game_names[0]);

    // The connection being made: the details and which game name is in use.
    std::mutex attempt_mutex;
    ConnectInfo attempt_info;       // guarded by attempt_mutex
    size_t attempt_game = 0;        // guarded by attempt_mutex
    // The Archipelago version the apworld is built for. APCpp would otherwise
    // announce 0.5.1, which a newer server may refuse.
    AP_NetworkVersion ap_version{ 0, 6, 7 };

    // So a misbehaving server cannot grow either queue without limit.
    constexpr size_t max_queued = 20000;

    std::mutex queue_mutex;
    std::deque<Event> events;       // guarded by queue_mutex
    std::deque<Message> messages;   // guarded by queue_mutex
    uint32_t item_index = 0;        // guarded by queue_mutex
    std::string slot_name;          // guarded by queue_mutex
    std::atomic<bool> active{ false };
    std::atomic<bool> deathlink_on{ false };
    std::atomic<const OfflineServer*> offline{ nullptr };   // the Offline Randomizer, if any

    // APCpp's thread only (or with it stopped):
    // Indices of notified items whose "Received X from Y" message has not
    // been read yet. APCpp queues each such message just after reporting its
    // item, in the same order, so they pair up first come, first served.
    std::deque<uint32_t> awaiting_sender;
    // A message APCpp queues is only read when it next calls us, which a
    // chat or item message does not do. After items arrive we bounce a
    // packet to our own slot; its echo calls us and the messages get read.
    bool drain_ping_out = false;
    constexpr const char* drain_tag = "TombaRecompDrain";

    std::mutex log_mutex;
    std::function<void(const std::string&)> log_out;   // guarded by log_mutex

    /* Writes a log line. */
    void log(const std::string& line) {
        std::lock_guard<std::mutex> lock{ log_mutex };
        if (log_out) {
            log_out(line);
        }
    }

    // True on a thread that is inside one of the calls below. APCpp logs from
    // those as well as from its network thread, and only on the network
    // thread may its message queue be touched.
    thread_local bool in_our_call = false;
    struct OurCall {
        // Nested calls (connect runs disconnect) keep the flag set until the
        // outermost one returns.
        bool outer = in_our_call;
        OurCall() { in_our_call = true; }
        ~OurCall() { in_our_call = outer; }
    };

    /* Creates an event for the game side. */
    Event make_event(EventType type, int64_t id = 0, uint32_t index = 0, bool notify = false) {
        Event e;
        e.type = type;
        e.id = id;
        e.index = index;
        e.notify = notify;
        return e;
    }

    /* Adds an event to the queue that the game thread reads. */
    void push_event(Event e) {
        std::lock_guard<std::mutex> lock{ queue_mutex };
        if (events.size() < max_queued) {
            events.push_back(std::move(e));
        }
    }

    // Copies APCpp's messages into ours. Only called on APCpp's network
    // thread, which is the only thread that ever adds to its queue.
    void drain_messages() {
        while (AP_IsMessagePending()) {
            AP_Message* msg = AP_GetLatestMessage();
            if (msg != nullptr) {
                Message out;
                out.text = msg->text;
                if (msg->type == AP_MessageType::ItemSend) {
                    auto* send = static_cast<AP_ItemSendMessage*>(msg);
                    out.item_send = true;
                    out.item = send->item;
                    out.sender = send->sendPlayer;
                    out.receiver = send->recvPlayer;
                } else if (msg->type == AP_MessageType::ItemRecv) {
                    auto* recv = static_cast<AP_ItemRecvMessage*>(msg);
                    out.item_recv = true;
                    out.item = recv->item;
                    out.sender = recv->sendPlayer;
                    if (!awaiting_sender.empty()) {
                        out.has_index = true;
                        out.index = awaiting_sender.front();
                        awaiting_sender.pop_front();
                    }
                }
                std::lock_guard<std::mutex> lock{ queue_mutex };
                if (messages.size() < max_queued) {
                    messages.push_back(std::move(out));
                }
            }
            AP_ClearLatestMessage();
        }
    }

    // ---- APCpp's callbacks, on its network thread ----

    /* Callback: a log line from the Archipelago library. */
    void on_log(std::string line) {
        log(line);
        if (!in_our_call) {
            drain_messages();
        }
    }

    // On APCpp's thread: our own slot echoes this back, which calls
    // on_bounced, which reads the messages queued meanwhile.
    void send_drain_ping() {
        if (drain_ping_out) return;
        int slot = AP_GetPlayerID();
        if (slot <= 0) return;
        drain_ping_out = true;
        std::vector<int64_t> slots{ slot };
        std::vector<std::string> tags{ drain_tag };
        AP_Bounce b;
        b.slots = &slots;
        b.tags = &tags;
        b.data = "{}";
        AP_SendBounce(b);
    }

    /* Callback: the server sends the item list again from the start. */
    void on_items_cleared() {
        drain_messages();
        awaiting_sender.clear();
        std::lock_guard<std::mutex> lock{ queue_mutex };
        item_index = 0;
        // The whole list is coming again, so items not yet taken go.
        events.erase(std::remove_if(events.begin(), events.end(),
                                    [](const Event& e) { return e.type == EventType::ItemReceived; }),
                     events.end());
        events.push_back(make_event(EventType::ResetItems));
    }

    /* Callback: an item arrived from the server. */
    void on_item_received(int64_t item, bool notify) {
        drain_messages();
        uint32_t index;
        {
            std::lock_guard<std::mutex> lock{ queue_mutex };
            index = item_index++;
            if (events.size() < max_queued) {
                events.push_back(make_event(EventType::ItemReceived, item, index, notify));
            }
        }
        if (notify) {
            // APCpp queues this item's message right after we return
            if (awaiting_sender.size() < max_queued) awaiting_sender.push_back(index);
            send_drain_ping();
        }
    }

    /* Callback: a location was checked on the server. */
    void on_location_checked(int64_t location) {
        drain_messages();
        push_event(make_event(EventType::LocationChecked, location));
    }

    /* Tells the server whether this client shares deaths. */
    void set_deathlink_tags(bool on) {
        deathlink_on = on;
        std::vector<std::string> tags;
        if (on) tags.push_back("DeathLink");
        AP_UpdateTags(tags);
    }

    /* Callback: a setting of the seed arrived. */
    void on_slot_data(const std::string& key, const std::string& value) {
        if (key == "deathlink") {
            // Here, on APCpp's thread, so the tag goes out in order
            set_deathlink_tags(json::parse(value).truthy());
        }
        Event e = make_event(EventType::SlotData);
        e.key = key;
        e.value = value;
        push_event(std::move(e));
    }

    /* Tells whether a server message has a tag. */
    bool has_tag(const AP_Bounce& b, const char* tag) {
        if (b.tags == nullptr) return false;
        for (const std::string& t : *b.tags)
            if (t == tag) return true;
        return false;
    }

    // Every Bounced packet: our drain echo, and other players' DeathLinks.
    void on_bounced(AP_Bounce b) {
        drain_messages();
        if (has_tag(b, drain_tag)) {
            drain_ping_out = false;
            return;
        }
        if (!has_tag(b, "DeathLink") || !deathlink_on) return;
        json::Value data = json::parse(b.data);
        const json::Value* source = data.find("source");
        const json::Value* cause = data.find("cause");
        std::string who = source && source->type == json::Value::Type::String ? source->string : "";
        {
            std::lock_guard<std::mutex> lock{ queue_mutex };
            if (who == slot_name) return;   // our own death coming back
        }
        Event e = make_event(EventType::DeathReceived);
        e.key = who;
        e.value = cause && cause->type == json::Value::Type::String ? cause->string : "";
        push_event(std::move(e));
    }

    /* Removes "ws://" and similar from an address. */
    std::string strip_scheme(const std::string& address) {
        for (const char* prefix : { "wss://", "ws://" }) {
            std::string p = prefix;
            if (address.compare(0, p.size(), p) == 0) {
                return address.substr(p.size());
            }
        }
        return address;
    }
}

/* Sets the function that receives the log lines. */
void set_log(std::function<void(const std::string&)> f) {
    std::lock_guard<std::mutex> lock{ log_mutex };
    log_out = std::move(f);
}

static bool start(const ConnectInfo& info, const char* game_name);

/* Connects to an Archipelago server. */
bool connect(const ConnectInfo& info) {
    OurCall guard;
    if (info.address.empty() || info.slot.empty()) {
        return false;
    }
    std::lock_guard<std::mutex> lock{ attempt_mutex };
    attempt_info = info;
    attempt_game = 0;
    return start(info, game_names[0]);
}

// Connects as `game_name`. attempt_mutex is held.
static bool start(const ConnectInfo& info, const char* game_name) {
    OurCall guard;
    offline = nullptr;   // a real room replaces the Offline Randomizer
    disconnect();
    {
        std::lock_guard<std::mutex> lock{ queue_mutex };
        events.clear();
        messages.clear();
        item_index = 0;
        slot_name = info.slot;
    }
    // APCpp's thread is stopped (disconnect() above), so these are ours
    awaiting_sender.clear();
    drain_ping_out = false;
    deathlink_on = false;
    std::string address = strip_scheme(info.address);
    try {
        AP_Init(address.c_str(), game_name, info.slot.c_str(), info.password.c_str());
        AP_SetClientVersion(&ap_version);
        AP_SetLoggingCallback(on_log);
        AP_SetItemClearCallback(on_items_cleared);
        AP_SetItemRecvCallback(on_item_received);
        AP_SetLocationCheckedCallback(on_location_checked);
        // DeathLink is ours (see set_deathlink in the header): APCpp's own
        // stays off, and every bounce comes to on_bounced.
        AP_SetDeathLinkSupported(false);
        AP_RegisterBouncedCallback(on_bounced);
        for (const std::string& key : info.slot_data_keys) {
            AP_RegisterSlotDataRawCallback(key, [key](std::string value) { on_slot_data(key, value); });
        }
        // "Received X from Y" lines, for the in-game popups.
        AP_EnableQueueItemRecvMsgs(true);
        AP_Start();
    }
    catch (const std::exception& e) {
        // AP_Init makes a data package cache folder in the working directory,
        // which can fail; nothing about that is worth taking the game down.
        log(std::string("APCpp could not start: ") + e.what());
        if (AP_IsInit()) {
            AP_Shutdown();
        }
        return false;
    }
    active = true;
    return true;
}

/* Closes the connection. */
void disconnect() {
    OurCall guard;
    active = false;
    if (AP_IsInit()) {
        // Stops and joins APCpp's network thread before clearing its state,
        // so no callback runs after this returns.
        AP_Shutdown();
    }
    std::lock_guard<std::mutex> lock{ queue_mutex };
    events.clear();
    messages.clear();
    item_index = 0;
}

/* State of the connection. */
Status status() {
    OurCall guard;
    if (!AP_IsInit()) {
        const OfflineServer* o = offline.load();
        return o ? o->status() : Status::Idle;
    }
    AP_ConnectionStatus s = AP_GetConnectionStatus();
    if (s == AP_ConnectionStatus::ConnectionRefused && active) {
        // A room generated before the rename knows the game as "Tomba!" and
        // refuses "Tomba! Recomp" (InvalidGame). APCpp does not say why it
        // was refused, so try each older name once; a wrong slot or password
        // is then refused under every name and ends as Refused.
        std::unique_lock<std::mutex> lock{ attempt_mutex, std::try_to_lock };
        if (lock.owns_lock() && attempt_game + 1 < game_name_count) {
            ++attempt_game;
            log(std::string("Refused as \"") + game_names[attempt_game - 1] + "\": trying again as \""
                + game_names[attempt_game] + "\" (a room generated before ap-1.0.0's rename).");
            const ConnectInfo info = attempt_info;
            if (start(info, game_names[attempt_game])) {
                return Status::Disconnected;   // connecting again
            }
            return Status::Refused;
        }
        if (!lock.owns_lock()) {
            return Status::Disconnected;       // another thread is trying again
        }
    }
    switch (s) {
        case AP_ConnectionStatus::Connected:         return Status::Connected;
        case AP_ConnectionStatus::Authenticated:     return Status::Authenticated;
        case AP_ConnectionStatus::ConnectionRefused: return Status::Refused;
        case AP_ConnectionStatus::Disconnected:
        default:                                     return Status::Disconnected;
    }
}

/* This player's slot number; -1 when not connected. */
int our_slot() {
    OurCall guard;
    return AP_IsInit() ? AP_GetPlayerID() : -1;
}

/* Tells the server which locations were checked. */
void send_locations(const std::vector<int64_t>& location_ids) {
    OurCall guard;
    if (const OfflineServer* o = offline.load(); o && !AP_IsInit()) {
        if (!location_ids.empty()) o->send_locations(location_ids);
        return;
    }
    if (!active || location_ids.empty()) {
        return;
    }
    AP_SendItem(std::set<int64_t>(location_ids.begin(), location_ids.end()));   // APCpp's name for LocationChecks
}

/* Tells the server that the game was finished. */
void send_goal_complete() {
    OurCall guard;
    if (const OfflineServer* o = offline.load(); o && !AP_IsInit()) {
        o->send_goal_complete();
        return;
    }
    if (active) {
        AP_StoryComplete();
    }
}

/* This player's name. */
std::string our_name() {
    if (const OfflineServer* o = offline.load(); o && !AP_IsInit()) return o->name;
    std::lock_guard<std::mutex> lock{ queue_mutex };
    return slot_name;
}

/* Tells whether deaths are shared. */
bool deathlink() {
    return deathlink_on;
}

/* Tells the other players that this one died. */
void send_death(const std::string& cause) {
    OurCall guard;
    if (!active || !deathlink_on) {
        return;
    }
    // The DeathLink packet every client sends (CommonClient.send_death)
    double now = std::chrono::duration<double>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    std::string data = "{\"time\":" + std::to_string(now) +
                       ",\"source\":" + json::quote(our_name()) +
                       ",\"cause\":" + json::quote(cause) + "}";
    std::vector<std::string> tags{ "DeathLink" };
    AP_Bounce b;
    b.tags = &tags;
    b.data = data;
    AP_SendBounce(b);
}

/* Takes the next event out of the queue; false when it is empty. */
bool poll_event(Event& out) {
    std::lock_guard<std::mutex> lock{ queue_mutex };
    if (events.empty()) {
        return false;
    }
    out = std::move(events.front());
    events.pop_front();
    return true;
}

/* Takes the next message out of the queue; false when it is empty. */
bool poll_message(Message& out) {
    std::lock_guard<std::mutex> lock{ queue_mutex };
    if (messages.empty()) {
        return false;
    }
    out = std::move(messages.front());
    messages.pop_front();
    return true;
}
}

namespace tombaap {
/* Uses a local server (Solo Randomizer) instead of the network. */
void set_offline(const OfflineServer* server) {
    OurCall guard;
    if (server && AP_IsInit()) return;   // a real room is running: it wins
    {
        std::lock_guard<std::mutex> lock{ queue_mutex };
        events.clear();
        messages.clear();
        item_index = 0;
    }
    offline = server;
}

/* Tells whether the local server is in use. */
bool offline_active() {
    return offline.load() != nullptr && !AP_IsInit();
}

/* Adds an event that comes from the local server. */
void offline_push_event(Event e) {
    if (!offline_active()) return;
    push_event(std::move(e));
}

/* Adds a message that comes from the local server. */
void offline_push_message(Message m) {
    if (!offline_active()) return;
    std::lock_guard<std::mutex> lock{ queue_mutex };
    if (messages.size() < max_queued) messages.push_back(std::move(m));
}
}
