/* --link PORT:TOKEN (port only, opt-in): up to four games share one GAME block, each player where they like.
 *
 * The launcher (tools/port_link.py, the Android LinkBridge.java) holds the connection to the relay (port2/link/worker.js,
 * where the messages are listed) and gives the game a loopback socket (runtime/link_net.c).  A message there is a u16
 * length and the message.
 *
 * Shared: the event flags, the scripts' variables, the picked-up items and chests, the inventory, AP, the vitality
 * limit, the purified areas and the map.  Every player's own: place, vitality, lives, weapon, clothes, exp, the items
 * switched on.  Each byte has a kind (kind_of) that says how two changes made at once join: flags only grow, amounts add
 * up, the scripts' variables take the last value.  The relay's block is the truth: it answers every change with the value
 * it now holds.  `srv` is that block, `seen` this game's GAME as last compared (what differs from it is a change of this
 * player's to send), `pend` the changes of a byte still unanswered.  The relay's values go into GAME only while nothing
 * is running that could mind (may_apply: the player free, or a room being loaded).
 *
 * The others in the same room are drawn by the player's own sprite tables (port_link_draw, at the end of drawPlayer) with
 * their hair recoloured: the frame is unpacked into a block of the port's memory that two private GP0 words put into the
 * player's VRAM slot just before the sprite's primitives and take out again after them (port_link_vram_op, shims/gpu.c),
 * so no VRAM of the game's is needed.  On the game's map screen each has the head marker at their place
 * (port_link_map). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port_runtime.h"
#include "panel_addrs.h"
#include "vram_block.h"
extern int port_guise;
int port_guise_draw(int who, void *o, int frame, void (*draw)(void *), Block *b);
int port_guise_icon(int who, Block *b, int u, int v, int tpage);
int port_guise_marker(int who, Block *b, int u, int v, int tpage);
int port_guise_icon_at(int who, int x, int y, unsigned short *c);

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef short s16;

int port_link_net_open(int port);
int port_link_net_send(const void *p, int n);
int port_link_net_recv(void *p, int cap);
int panel_in_play(void);
void port_toast_push(const char *title, const char *name, const u8 *icon, int iw, int ih);

int port_link_on;
const char *port_link_arg;
int port_link_slot;             /* this player's place in the room, 0..3: the hair colour */

#define SIZE 0x988
#define SLOTS 4
#define GAME_P ((u8 *)PORT_M0(PORT_A_GAME))
#define PLAYER_P ((u8 *)PORT_M0(PORT_A_PLAYER))
#define GV(o) (*(u8 *)PORT_M0(PORT_A_GVARS + (o)))
#define G_FLAGS 0x444
#define G_VARS 0x544
#define G_ITEMS 0x744
#define G_SLOTS 0x844
#define G_COUNT 0x944
#define G_AP 0x0C

/* ------------------------------------------------------------------ what is shared */
enum { K_NONE, K_OR, K_MAX, K_ADD, K_SET, K_ADD32 };
static u8 kind[SIZE];
/* the scripts' variables that are about this player, not the world: followers, items switched on, the saved gauges
   behind them, the player's control flags, the races' clocks */
static const short OWN_VARS[][2] = {
    {0x54B, 1}, {0x57B, 1}, {0x582, 1}, {0x597, 2}, {0x5A6, 1}, {0x5B3, 1}, {0x670, 6}, {0x682, 1}, {0x68D, 1},
    {0x698, 2}, {0x69B, 1}, {0x6A4, 3}, {0x729, 8}, {0x736, 1},
};
static void kinds(void) {
    memset(kind + 0x34, K_OR, 0x400);                 /* picked-up items and chests, 32 bytes an area */
    memset(kind + G_FLAGS, K_MAX, 0x100);
    memset(kind + G_VARS, K_SET, 0x200);
    memset(kind + G_ITEMS, K_ADD, 0x100);
    memset(kind + 0x963, K_OR, 1 + 24);               /* purified areas, the map's revealed regions */
    kind[0x11] = K_MAX;                               /* the vitality limit */
    kind[0x71F] = K_MAX;
    kind[0x720] = K_MAX;
    kind[G_AP] = K_ADD32;
    for (unsigned i = 0; i < sizeof OWN_VARS / sizeof OWN_VARS[0]; i++) memset(kind + OWN_VARS[i][0], K_NONE, OWN_VARS[i][1]);
}
static u8 srv[SIZE], seen[SIZE], pend[SIZE];
static int have_srv, sent_first, joined, online;
static u32 rd32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }
static void wr32(u8 *p, u32 v) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; }

/* ------------------------------------------------------------------ the players */
typedef struct {
    s16 x, y, z;
    u16 frame, body, pants;     /* sprite frame, the two CLUTs */
    u8 area, section, type, facing, angle, visible, lives;
    u8 who;                     /* the character (guise.c), sent above `visible` */
    signed char depth;
} Pose;
#define POSE_BYTES 20
#define POSE_US 40000            /* between two poses of one message */
#define POSES 5                  /* in a message at most */
#define QUEUE 32
typedef struct {
    int here;                   /* in the room (roster) */
    int known;                  /* a pose has arrived */
    char name[64];
    Pose to;                    /* the newest pose */
    Pose q[QUEUE];              /* the poses with the time each is shown at */
    unsigned long long at[QUEUE];
    int head, n;
} Mate;
static Mate mates[SLOTS];
static int who_is(int slot) { return slot == port_link_slot ? port_guise : mates[slot].to.who; }

/* ------------------------------------------------------------------ the socket */
static u8 in[1 << 15], out[1 << 15];
static int in_n, out_n, net_ok;
static void put(u8 type, const u8 *p, int n) {
    if (!net_ok || !online || out_n + 3 + n > (int)sizeof out) return;
    out[out_n++] = (u8)(n + 1);
    out[out_n++] = (u8)((n + 1) >> 8);
    out[out_n++] = type;
    memcpy(out + out_n, p, n);
    out_n += n;
}
static void lost(void) {
    net_ok = online = 0;
    port_printf("[link] the launcher's end is gone\n");
}
static void flush(void) {
    if (!net_ok || !out_n) return;
    int r = port_link_net_send(out, out_n);
    if (r < 0) { lost(); return; }
    out_n -= r;
    memmove(out, out + r, out_n);
}

/* the notice's picture: the HUD's lives icon in the player's hair colour, a plain square of it before the HUD is loaded */
#define NI 96
unsigned short port_link_hair(unsigned short c, int slot);
static const u8 *notice_icon(int slot) {
    static u8 px[NI * NI * 4];
    extern u16 *port_vram(void);
    const u16 *v = port_vram(), *pal = v + 481 * 1024 + 368;
    int hud = panel_in_play();
    memset(px, 0, sizeof px);
    for (int y = 0; y < NI; y++) for (int x = 0; x < NI; x++) {
        int u = x / 3, w = y / 3 - 4;
        u16 c = 0;
        if (hud && w >= 0 && w < 24) c = pal[v[(256 + 56 + w) * 1024 + 320 + (128 + u) / 4] >> (u & 3) * 4 & 15];
        if (w >= 0 && w < 24 && port_guise_icon_at(who_is(slot), u, w, &c)) goto put;
        if (!hud && x > 11 && x < NI - 12 && y > 11 && y < NI - 12) c = 0x7D9F;
        if (!c) continue;
        c = port_link_hair(c, slot);
    put:
        if (!c) continue;
        u8 *p = px + (y * NI + x) * 4;
        p[0] = (c & 31) << 3, p[1] = (c >> 5 & 31) << 3, p[2] = (c >> 10 & 31) << 3, p[3] = 255;
    }
    return px;
}
static void notice(const char *who, int what, int slot) {
    /* joined / left / no connection / connected again, by --lang (0 English, 1 French, 2 German, 3 Italian, 4 Dutch,
       5 Spanish, 6 Portuguese, 7 Swedish, 8 Danish) */
    static const char *const T[9][4] = {
        {"joined the game", "left the game", "Connection lost", "Connected again"},
        {"a rejoint la partie", "a quitt\xC3\xA9 la partie", "Connexion perdue", "Connexion r\xC3\xA9tablie"},
        {"ist dem Spiel beigetreten", "hat das Spiel verlassen", "Verbindung verloren", "Wieder verbunden"},
        {"si \xC3\xA8 unito alla partita", "ha lasciato la partita", "Connessione persa", "Di nuovo connesso"},
        {"doet mee", "heeft het spel verlaten", "Verbinding verbroken", "Weer verbonden"},
        {"se ha unido a la partida", "ha salido de la partida", "Conexi\xC3\xB3n perdida", "Conectado de nuevo"},
        {"entrou no jogo", "saiu do jogo", "Liga\xC3\xA7\xC3\xA3o perdida", "Ligado de novo"},
        {"gick med i spelet", "l\xC3\xA4mnade spelet", "Anslutningen br\xC3\xB6ts", "Ansluten igen"},
        {"er med i spillet", "forlod spillet", "Forbindelsen blev afbrudt", "Forbundet igen"},
    };
    int l = port_lang >= 0 && port_lang < 9 ? port_lang : 0;
    port_printf("[link] %s%s%s\n", who, *who ? " " : "", T[0][what]);
    port_toast_push(T[l][what], who, notice_icon(slot), NI, NI);
}

/* ------------------------------------------------------------------ GAME <-> the relay's block */
/* item `id` has n pieces now: the menu's list (addItemToInventory / removeItemFromInventory without the pop-up) */
static void item_slots(int id, int n) {
    u8 *g = GAME_P, *s = g + G_SLOTS;
    u16 *count = (u16 *)(g + G_COUNT);
    int c = *count > 255 ? 255 : *count, i;
    for (i = 0; i < c && s[i] != id; i++) ;
    if (n && i == c && c < 255) {
        memmove(s + 1, s, c);
        s[0] = (u8)id;
        *count = (u16)(c + 1);
        *(u16 *)(g + G_COUNT + 2) |= 0x8000;
    } else if (!n && i < c) {
        memmove(s + i, s + i + 1, c - 1 - i);
        *count = (u16)(c - 1);
    }
}
/* addPlayerAP: the total, the level and lives it brings, the HUD's digits */
static void add_ap(int n) {
    extern void addPlayerAP(int);
    addPlayerAP(n);
}
/* the items of this room picked up by the others since it was loaded: updateItemObject takes them away
   (port/fixes.txt) */
static u8 taken[32];
int port_link_taken(const void *item) {
    const u8 *o = item;
    return port_link_on && !(o[0x0C] & 0x80) && taken[o[0x6B] >> 3] >> (o[0x6B] & 7) & 1;
}
/* the relay's values into GAME, with what this player changed since the last look on top */
static void apply_srv(void) {
    extern void printEventMessage(int, int), playJingle(int), SfxPlay(int);
    u8 *g = GAME_P;
    int done = -1, begun = -1;
    for (int i = 0; i < SIZE; i++) {
        int now = srv[i], mine = g[i];
        if (!kind[i] || pend[i]) continue;
        if (kind[i] == K_ADD32) {
            u32 a = rd32(srv + i), b = rd32(seen + i);
            if (a != b) {
                add_ap((int)(a - b));
                wr32(seen + i, rd32(seen + i) + (a - b));
            }
            continue;
        }
        if (now == seen[i]) continue;
        if (kind[i] == K_OR) mine |= now;
        else if (kind[i] == K_MAX) mine = mine > now ? mine : now;
        else if (kind[i] == K_ADD) {
            mine += now - seen[i];
            mine = mine < 0 ? 0 : mine > 255 ? 255 : mine;
        } else if (mine == seen[i]) mine = now;
        if (i >= G_FLAGS && i < G_FLAGS + 0x100 && joined) {
            if (now == 0xFF && g[i] != 0xFF) done = i - G_FLAGS;
            else if (now && !g[i]) begun = i - G_FLAGS;
        }
        if (kind[i] == K_OR && i >= 0x34 && i < 0x434) {
            int a = g[0] == 0x10 ? 7 : g[0] == 0x11 ? 0xC : g[0];       /* (testAreaFlagBit's areas) */
            if ((i - 0x34) / 32 == a) taken[(i - 0x34) % 32] |= mine & ~g[i];
        }
        seen[i] = (u8)now;
        g[i] = (u8)mine;
        if (kind[i] == K_ADD) item_slots(i - G_ITEMS, mine);
    }
    /* the event's title, as for the player who did it (setEventComplete / setEventStarted without their AP: that comes
       with the AP).  Event 10 has none. */
    if (done > 0 && done != 10) {
        extern void FUN_8005aa74(int, int, int, int);
        FUN_8005aa74(done, 1, 1, 0);
        playJingle(2);
        port_printf("[link] event %d completed by another player\n", done);
    } else if (begun > 0 && begun != 10) {
        extern void FUN_8005aa74(int, int, int, int);
        FUN_8005aa74(begun, 0, 0x3c, 0);
        SfxPlay(0x2a);
        port_printf("[link] event %d started by another player\n", begun);
    }
}
/* this player's changes since the last look, sent */
static void send_changes(void) {
    static u8 m[8192];
    u8 *g = GAME_P;
    int n = 0;
    for (int i = 0; i < SIZE && n < 4000; i++) {
        if (!kind[i]) continue;
        if (kind[i] == K_ADD32) {
            u32 d = rd32(g + i) - rd32(seen + i);
            if (!d) continue;
            m[n] = i, m[n + 1] = i >> 8, m[n + 2] = 5;
            wr32(m + n + 3, d);
            n += 7;
            wr32(seen + i, rd32(g + i));
            pend[i]++;
            continue;
        }
        int d = g[i] - seen[i];
        if (!d) continue;
        if (kind[i] == K_OR && !(g[i] & ~seen[i])) { seen[i] = g[i]; continue; }     /* (only grows) */
        if (kind[i] == K_MAX && d < 0) { seen[i] = g[i]; continue; }
        if (kind[i] == K_ADD) d = d < -128 ? -128 : d > 127 ? 127 : d;
        m[n] = i, m[n + 1] = i >> 8, m[n + 2] = kind[i], m[n + 3] = kind[i] == K_ADD ? (u8)d : g[i];
        n += 4;
        seen[i] = kind[i] == K_ADD ? (u8)(seen[i] + d) : g[i];
        pend[i]++;
    }
    if (n) put(2, m, n);
}
/* the game's main task: gameplay running with a whole GAME */
static u16 *task(void) {
    u8 *t = *(u8 **)PORT_SPAD(0x1D4);
    return port_is_ram_ptr(t) ? (u16 *)(t + 0x48) : 0;
}
/* the game proper: the side view (1), the go-karts (2), the views from above and the tunnels (4, 5, 6) */
static int playing(const u16 *t) { return t[3] == 1 && (t[2] == 1 || t[2] == 2 || (t[2] >= 4 && t[2] <= 6)); }
/* nothing is running that a change could upset */
static int may_apply(const u16 *t) {
    if (t[2] == 7 || t[2] == 0) return 1;                   /* the way to another room */
    return playing(t) && PLAYER_P[4] == 1 && GV(0x0F) == 0 && GV(0x12) == 0 && GV(0x0E) == 0 &&
           GAME_P[0x15] == 0;
}

/* ------------------------------------------------------------------ messages */
static void pose_read(const u8 *p, Pose *o) {
    o->area = p[0], o->section = p[1], o->type = p[2], o->facing = p[3], o->angle = p[4];
    o->visible = p[5] & 1, o->who = p[5] >> 4;
    o->depth = (signed char)p[6], o->lives = p[7];
    o->x = (s16)(p[8] | p[9] << 8), o->y = (s16)(p[10] | p[11] << 8), o->z = (s16)(p[12] | p[13] << 8);
    o->frame = (u16)(p[14] | p[15] << 8), o->body = (u16)(p[16] | p[17] << 8), o->pants = (u16)(p[18] | p[19] << 8);
}
static void pose_write(u8 *p, const Pose *o) {
    p[0] = o->area, p[1] = o->section, p[2] = o->type, p[3] = o->facing, p[4] = o->angle, p[5] = (u8)((o->visible != 0) | o->who << 4);
    p[6] = (u8)o->depth, p[7] = o->lives;
    p[8] = o->x, p[9] = o->x >> 8, p[10] = o->y, p[11] = o->y >> 8, p[12] = o->z, p[13] = o->z >> 8;
    p[14] = o->frame, p[15] = o->frame >> 8, p[16] = o->body, p[17] = o->body >> 8, p[18] = o->pants, p[19] = o->pants >> 8;
}
/* the poses of one message: shown one after the other, POSE_US apart, a little late so that the next message is here by
   the time they run out */
static void poses_in(Mate *a, const u8 *p, int n) {
    unsigned long long now = port_time_us(), t = a->n ? a->at[(a->head + a->n - 1) % QUEUE] + POSE_US : 0;
    if (t < now || t > now + 400000) t = now + (n > 1 ? 60000 : 0);
    for (; n > 0; n--, p += POSE_BYTES, t += POSE_US) {
        if (a->n == QUEUE) a->head = (a->head + 1) % QUEUE, a->n--;
        pose_read(p, &a->to);
        a->q[(a->head + a->n) % QUEUE] = a->to;
        a->at[(a->head + a->n++) % QUEUE] = t;
    }
    a->known = 1;
}
static Pose pose_now(Mate *a) {
    unsigned long long now = port_time_us();
    const Pose *q;
    Pose p;
    int dx, dy, dz, k;
    while (a->n > 1 && a->at[(a->head + 1) % QUEUE] <= now) a->head = (a->head + 1) % QUEUE, a->n--;
    p = a->q[a->head];
    if (a->n < 2 || a->at[a->head] > now) return p;
    q = &a->q[(a->head + 1) % QUEUE];
    dx = q->x - p.x, dy = q->y - p.y, dz = q->z - p.z;
    k = (int)((now - a->at[a->head]) * 256 / (a->at[(a->head + 1) % QUEUE] - a->at[a->head]));
    /* another room or a jump of a screen is no walk */
    if (q->area != p.area || q->section != p.section || abs(dx) > 200 || abs(dy) > 200 || abs(dz) > 200) return p;
    p.x = (s16)(p.x + dx * k / 256), p.y = (s16)(p.y + dy * k / 256), p.z = (s16)(p.z + dz * k / 256);
    return p;
}
static void message(const u8 *m, int n) {
    int type = m[0];
    m++, n--;
    if (type == 0x90 && n >= 1) {
        int was = online;
        online = m[0] == 1;
        if (!online && was) {
            /* what was sent without an answer goes again: back to the relay's last value */
            for (int i = 0; i < SIZE; i++)
                if (pend[i]) {
                    pend[i] = 0;
                    if (kind[i] == K_ADD32) memcpy(seen + i, srv + i, 4);
                    else seen[i] = srv[i];
                }
            out_n = 0;
            for (int i = 0; i < SLOTS; i++) mates[i].here = 0;
            notice("", 2, port_link_slot);
        }
    } else if (type == 0x81 && n >= 2) {
        port_link_slot = m[0] & 3;
        sent_first = 0;
        if (!m[1]) have_srv = joined = 0;
        port_printf("[link] player %d, the room %s\n", port_link_slot + 1, m[1] ? "goes on" : "is new");
        if (have_srv) notice("", 3, port_link_slot);
    } else if (type == 0x82 && n >= 1) {
        int here[SLOTS] = {0};
        const u8 *p = m + 1, *end = m + n;
        for (int i = 0; i < m[0] && p + 3 <= end && p + 3 + p[2] <= end; i++, p += 3 + p[2]) {
            int s = p[0] & 3, len = p[2] < 63 ? p[2] : 63;
            memcpy(mates[s].name, p + 3, len);
            mates[s].name[len] = 0;
            here[s] = p[1];
        }
        for (int s = 0; s < SLOTS; s++) {
            if (s == port_link_slot || here[s] == mates[s].here) continue;
            mates[s].here = here[s];
            if (!here[s]) mates[s].known = mates[s].n = 0;
            notice(mates[s].name, here[s] ? 0 : 1, s);
        }
    } else if (type == 0x83 && n > 1 && (n - 1) % POSE_BYTES == 0) {
        poses_in(&mates[m[0] & 3], m + 1, (n - 1) / POSE_BYTES);
    } else if (type == 0x84 && n == SIZE) {
        memcpy(srv, m, SIZE);
        memset(pend, 0, sizeof pend);
        have_srv = 1;
        if (sent_first) joined = 0;                       /* somebody else's was first: theirs is the room's world */
    } else if (type == 0x85 && n >= 1) {
        int mine = m[0] == port_link_slot;
        for (int i = 1; i + 4 <= n; i += 3 + m[i + 2]) {
            int off = m[i] | m[i + 1] << 8, w = m[i + 2];
            if ((w != 1 && w != 4) || off + w > SIZE || i + 3 + w > n) break;
            memcpy(srv + off, m + i + 3, w);
            if (mine && pend[off]) pend[off]--;
        }
    }
}
static void receive(void) {
    while (net_ok) {
        int r = port_link_net_recv(in + in_n, (int)sizeof in - in_n), at = 0;
        if (r < 0) { lost(); return; }
        in_n += r;
        while (in_n - at >= 2) {
            int n = in[at] | in[at + 1] << 8;
            if (n < 1 || n + 2 > (int)sizeof in) { lost(); return; }
            if (in_n - at < 2 + n) break;
            message(in + at + 2, n);
            at += 2 + n;
        }
        in_n -= at;
        memmove(in, in + at, in_n);
        if (r == 0) return;
    }
}

/* this player's pose: 25 a second in five messages while somebody shares the room, one a second otherwise; every 2 s
   when nothing moves */
static void send_pose(void) {
    static Pose last;
    static unsigned long long t_last;
    static u8 m[POSES * POSE_BYTES];
    static int held;
    unsigned long long now = port_time_us(), wait = 1000000;
    u8 *o = PLAYER_P;
    int near = 0;
    Pose p;
    const void *anim = *(void **)(o + 0x24);
    if (!port_is_ram_ptr(anim)) return;
    memset(&p, 0, sizeof p);
    p.area = GAME_P[0], p.section = GAME_P[2], p.lives = GAME_P[0x20];
    p.x = *(s16 *)(o + 0x12), p.y = *(s16 *)(o + 0x16), p.z = *(s16 *)(o + 0x1A);
    p.type = o[2], p.visible = o[1] != 0, p.who = (u8)port_guise;
    p.frame = *(const u16 *)anim;
    p.body = *(u16 *)(o + 0x08), p.pants = *(u16 *)(o + 0xC4);
    p.angle = o[0x8C];
    p.depth = (signed char)o[0x0F];
    {
        extern u8 *PLAYER_EXT;
        p.facing = p.type ? o[0x2E] & 7 : (o[0x9D] ? PLAYER_EXT[7] : o[0x2E]) & 1;
    }
    for (int i = 0; i < SLOTS; i++)
        if (mates[i].here && mates[i].known && mates[i].to.area == p.area && mates[i].to.section == p.section) near = 1;
    if (near) wait = now - t_last < 2 * POSE_US ? POSE_US : 0;
    if (!memcmp(&p, &last, sizeof p)) {
        if (held && now - t_last >= POSE_US) put(1, m, held * POSE_BYTES), held = 0;     /* stopped: the rest goes now */
        wait = 2000000;
    }
    if (p.area != last.area || p.section != last.section) {
        wait = 0;
        memset(taken, 0, sizeof taken);
    }
    if (now - t_last < wait) return;
    t_last = near && t_last + 2 * POSE_US > now ? t_last + POSE_US : now;
    last = p;
    pose_write(m + held++ * POSE_BYTES, &p);
    if (near && held < POSES) return;
    put(1, m, held * POSE_BYTES);
    held = 0;
}

/* gameMainTask, once a game loop (port/fixes.txt) */
void port_link_tick(void) {
    static int started, was_play;
    static u32 last_time;
    u16 *t;
    u32 time;
    if (!port_link_on) return;
    if (!started) {
        const char *c = strchr(port_link_arg, ':');
        started = 1;
        kinds();
        net_ok = port_link_net_open(atoi(port_link_arg));
        if (!net_ok || !c) { net_ok = 0; port_printf("[link] cannot reach the launcher (%s)\n", port_link_arg); return; }
        out_n = (int)strlen(c + 1);
        memcpy(out, c + 1, out_n);
    }
    receive();
    t = task();
    time = *(u32 *)(GAME_P + 8);
    if (!t || t[0] != 1 || t[1] != 1 || !time || !panel_in_play()) {
        if (!t || t[0] != 1 || t[1] != 1 || !time) was_play = joined = 0;
        flush();
        return;
    }
    if (was_play && (time < last_time || time > last_time + 3000)) joined = 0;     /* (another save was loaded) */
    was_play = 1;
    last_time = time;
    if (!joined && (have_srv || online) && may_apply(t)) {
        if (have_srv) {                   /* the room's world replaces this save's */
            u8 *g = GAME_P;
            memset(pend, 0, sizeof pend);
            for (int i = 0; i < SIZE; i++)
                if (kind[i] && kind[i] != K_ADD32) g[i] = srv[i];
            {
                int lives = g[0x20];                      /* (the levels up to there bring none) */
                wr32(g + G_AP, 0);
                add_ap((int)rd32(srv + G_AP));
                g[0x20] = (u8)lives;
            }
            for (int i = 0; i < 256; i++) item_slots(i, g[G_ITEMS + i]);
            memcpy(seen, g, SIZE);
            joined = 1;
            port_printf("[link] in the room's world\n");
        } else {                          /* the first one in: this game is the room's world */
            put(3, GAME_P, SIZE);
            memcpy(srv, GAME_P, SIZE);
            memcpy(seen, GAME_P, SIZE);
            memset(pend, 0, sizeof pend);
            sent_first = have_srv = joined = 1;
            port_printf("[link] this save is the room's world\n");
        }
    }
    if (joined) {
        if (online) send_changes();
        if (may_apply(t)) apply_srv();
    }
    if (playing(t)) send_pose();
    flush();
}

/* ------------------------------------------------------------------ hair */
/* the hair's pink of a CLUT turned to the player's colour: 1 blue, 2 green, 3 yellow (0: as it is).  Only Tombas take
   one: the 100 Year Old Man keeps his white hair, and the Tomba after him has the colour he leaves free */
unsigned short port_link_hair(unsigned short c, int slot) {
    int r = c & 31, g = c >> 5 & 31, b = c >> 10 & 31, t;
    for (int i = slot - 1; i >= 0; i--) if (who_is(i)) slot--;
    if (!slot || r <= g + 5 || b <= g + 1 || r < b) return c;
    switch (slot) {
    case 1: t = r, r = g, g = (g + b) / 2, b = t; break;
    case 2: t = r, r = g, b = (g * 2 + b) / 3 - (t > 26 ? 3 : 0), g = t - 3; if (b < 0) b = 0; break;
    default: b = g / 2, g = r - (r - g) / 3; break;
    }
    return (u16)((c & 0x8000) | r | g << 5 | b << 10);
}

/* ------------------------------------------------------------------ drawing */
static Block blocks[SLOTS][2];             /* two: the ordering table of the last frame may still be drawn */
#define MAP_BESIDE 24                      /* two in one room: their heads side by side on the map */
extern u16 *port_vram(void);
extern char *CURRENT_OT;

/* the primitives a draw function just added (NEXT_PRIM from `first` on, all in one place of the ordering table) drawn
   with `op`'s block in the VRAM: put in before them, taken out after (shims/gpu.c, the private words 1D and 1C) */
static u32 *op_prim(u32 cmd, const VramOp *op) {
    u32 *p = (u32 *)NEXT_PRIM;
    p[1] = cmd << 24 | 0x4C4B;
    p[2] = (u32)(unsigned long)op;
    NEXT_PRIM += 12;
    return p;
}
#define A24(p) ((u32)(unsigned long)(p) & 0xFFFFFF)
void port_vram_wrap(char *first, const VramOp *op) {
    u32 *ot = (u32 *)CURRENT_OT, *in_, *out_, last = 0, from = A24(first), to = A24(NEXT_PRIM);
    int i;
    for (i = 0; i < 0xCA0 / 4 && !last; i++)
        if ((ot[i] & 0xFFFFFF) >= from && (ot[i] & 0xFFFFFF) < to) last = ot[i--] & 0xFFFFFF;
    if (!last) return;                                   /* (nothing on the screen) */
    in_ = op_prim(0x1D, op), out_ = op_prim(0x1C, op);
    in_[0] = 2u << 24 | last;
    out_[0] = 2u << 24 | (*(u32 *)first & 0xFFFFFF);
    *(u32 *)first = (*(u32 *)first & 0xFF000000) | A24(out_);
    ot[i] = (ot[i] & 0xFF000000) | A24(in_);
}
static void clut_row(u16 *d, unsigned clut, int slot) {
    const u16 *v = port_vram() + (clut >> 6 & 511) * 1024 + (clut & 63) * 16;
    for (int i = 0; i < 16; i++) d[i] = port_link_hair(v[i], slot);
}

/* the player's draw function on a copy of the player's object with the other's pose; the frame it needs is said to be in
   the VRAM slot already (PLAYER_EXT + 0x28), since the block brings it */
static void draw_mate(int slot, const Pose *p, void (*draw)(void *)) {
    extern void unpackSpriteFrame(int, int, u8 *, int);
    extern u8 *PLAYER_EXT;
    static u8 tim[0x4000] __attribute__((aligned(4))), obj[0x100] __attribute__((aligned(4)));
    static u16 anim[4];
    u8 *frames = *(u8 **)PORT_SPAD(p->type ? 0x350 : 0x348), *spr = *(u8 **)(PLAYER_P + 0x3C);
    u16 *resident = (u16 *)(PLAYER_EXT + 0x28) + SPAD16(0x1F4), was = *resident;
    u32 at = *(u32 *)(PLAYER_EXT + 0x18);
    Block *b = &blocks[slot][port_frame & 1];
    int n, w, h;
    char *first = NEXT_PRIM;
    memcpy(obj, PLAYER_P, sizeof obj);
    anim[0] = p->frame;
    *(void **)(obj + 0x24) = anim;
    *(s16 *)(obj + 0x12) = p->x, *(s16 *)(obj + 0x16) = p->y, *(s16 *)(obj + 0x1A) = p->z;
    *(u16 *)(obj + 0x2E) = p->facing;
    obj[0x9D] = 0, obj[0x8C] = p->angle, obj[0x0F] = (u8)p->depth;
    if (port_guise_draw(p->who, obj, p->frame, draw, b)) {
        *(u32 *)(PLAYER_EXT + 0x18) = at;
        return;
    }
    if (!port_is_ram_ptr(frames) || !port_is_ram_ptr(spr) || p->frame >= rd32(frames)) return;
    n = *(u16 *)(spr + 4 * p->frame);
    if (n < 1 || n > 8) return;
    unpackSpriteFrame((int)(unsigned long)frames, p->frame, tim, 0);
    w = *(u16 *)(tim + 0x10), h = *(u16 *)(tim + 0x12);
    if (w > BW - 1 || h > BH - 4) return;
    memset(b->px, 0, sizeof b->px);
    clut_row(b->px[0], p->body, slot);
    clut_row(b->px[1], p->pants, 0);
    for (int i = 0; i < h; i++) memcpy(&b->px[4 + i][1], tim + 0x14 + i * w * 2, w * 2);
    b->op.x = SPAD16(0x1F4) * BW, b->op.y = 0, b->op.w = BW, b->op.h = BH, b->op.data = &b->px[0][0];
    *(u16 *)(obj + 0x08) = (u16)SPAD16(0x1F4);           /* CLUT rows 0 and 1 of the block */
    *(u16 *)(obj + 0xC4) = (u16)(SPAD16(0x1F4) | 0x40);
    *resident = p->frame;
    draw(obj);
    *resident = was;
    *(u32 *)(PLAYER_EXT + 0x18) = at;
    port_vram_wrap(first, &b->op);
}
/* drawPlayer (port/fixes.txt): the player with their own hair colour, then the others */
void port_link_draw(void *o, void (*draw)(void *)) {
    char *first = NEXT_PRIM;
    static Block mine[2];                                /* (the CLUT rows only: the frame is in the slot already) */
    static Block other[2];
    const u16 *now = *(const u16 **)((u8 *)o + 0x24);
    if (port_guise && port_is_ram_ptr(now) &&
        port_guise_draw(port_guise, o, *now, draw, &other[port_frame & 1])) ;
    else if (!port_link_on || !port_link_slot) draw(o);
    else {
        u16 *w08 = (u16 *)((u8 *)o + 0x08), was = *w08;
        Block *b = &mine[port_frame & 1];
        clut_row(b->px[0], was, port_link_slot);
        b->op.x = SPAD16(0x1F4) * BW, b->op.y = 0, b->op.w = BW, b->op.h = 1, b->op.data = &b->px[0][0];
        *w08 = (u16)SPAD16(0x1F4);
        draw(o);
        *w08 = was;
        port_vram_wrap(first, &b->op);
    }
    if (!port_link_on || o != (void *)PLAYER_P) return;
    for (int i = 0; i < SLOTS; i++) {
        Pose p;
        if (i == port_link_slot || !mates[i].here || !mates[i].known) continue;
        p = pose_now(&mates[i]);
        if (p.area == GAME_P[0] && p.section == GAME_P[2] && p.visible && p.type == ((u8 *)o)[2]) draw_mate(i, &p, draw);
    }
}
/* the map screen (port/fixes.txt, func_800EFD6C): `head` the marker of the player's place, `rooms` [area][section] */
static void map_marker(void *obj, int slot, void (*draw)(void *), Block *b) {
    char *first = NEXT_PRIM;
    unsigned clut = *(u16 *)((u8 *)obj + 0x08);
    int his;
    draw(obj);
    if (NEXT_PRIM == first) return;
    /* (a POLY_FT4: u0 v0 clut at 0C, tpage at 16) */
    his = port_guise_marker(who_is(slot), b, (u8)first[0x0C], (u8)first[0x0D], *(u16 *)(first + 0x16));
    if (his) *(u16 *)(first + 0x0E) = (u16)his;
    else {
        if (!port_link_on || !slot) return;
        clut_row(b->px[0], clut, slot);
        b->op.x = (clut & 63) * 16, b->op.y = clut >> 6 & 511, b->op.w = 16, b->op.h = 1, b->op.data = &b->px[0][0];
    }
    port_vram_wrap(first, &b->op);
}
void port_link_map(void *head, void *rooms, void (*draw)(void *)) {
    static u8 obj[0x100] __attribute__((aligned(4)));
    static Block rows[SLOTS][2];
    if (!port_link_on) { map_marker(head, port_link_slot, draw, &rows[0][port_frame & 1]); return; }
    for (int i = -1; i < SLOTS; i++) {
        /* the player's own last: the first drawn is the nearest in one place of the ordering table */
        int slot = i < 0 ? port_link_slot : i, beside = 0;
        const Pose *p = &mates[slot].to;
        if (i == port_link_slot) continue;
        memcpy(obj, head, sizeof obj);
        if (i >= 0) {
            s16 *at;
            if (!mates[i].here || !mates[i].known || p->area >= 0x14) continue;
            at = ((s16 **)rooms)[p->area];
            if (!port_is_ram_ptr(at)) continue;
            at += p->section * 4;
            if (p->area == GAME_P[0] && p->section == GAME_P[2]) beside++;
            for (int k = 0; k < i; k++)
                if (k != port_link_slot && mates[k].here && mates[k].known && mates[k].to.area == p->area &&
                    mates[k].to.section == p->section) beside++;
            *(int *)(obj + 0x10) = (at[0] + beside * MAP_BESIDE) << 16;
            *(int *)(obj + 0x14) = (at[1] - 0x14) << 16;
            *(int *)(obj + 0x18) = (at[2] - 0x14) << 16;
        }
        map_marker(obj, slot, draw, &rows[slot][port_frame & 1]);
    }
}
/* the second screen's map (runtime/panel_side.inc): where the player of a place is, if it is another one in this room */
int port_link_mate(int slot, int *x, int *y, int *above, int *way) {
    const Pose *p = &mates[slot].to;
    if (slot == port_link_slot || !mates[slot].here || !mates[slot].known || p->area != GAME_P[0] ||
        p->section != GAME_P[2]) return 0;
    *x = p->x, *y = p->y, *above = p->type, *way = p->facing;
    return 1;
}
/* drawHud (port/fixes.txt): everybody's lives side by side, the player's first, each icon in the hair's colour */
void port_link_lives(void *o, int x, int y, void (*draw)(void *, int, int)) {
    static Block rows[SLOTS][2];
    u8 *lives = GAME_P + 0x20, was = *lives;
    for (int i = -1; i < SLOTS; i++) {
        int slot = i < 0 ? port_link_slot : i;
        Block *b = &rows[slot][port_frame & 1];
        char *first = NEXT_PRIM;
        unsigned clut;
        char *icon;
        int his;
        if (i >= 0 && !port_link_on) break;
        if (i == port_link_slot || (i >= 0 && (!mates[i].here || !mates[i].known))) continue;
        if (i >= 0) *lives = mates[i].to.lives ? mates[i].to.lives : 1;
        draw(o, x, y);
        icon = first + (*lives > 10 ? 2 : 1) * 0x14;     /* one or two digits, then the icon (SPRT) and its DR_TPAGE */
        clut = *(u16 *)(icon + 0x0E);
        his = port_guise_icon(who_is(slot), b, (u8)icon[0x0C], (u8)icon[0x0D], *(u16 *)(icon + 0x18));
        if (his) *(u16 *)(icon + 0x0E) = (u16)his;
        else {
            clut_row(b->px[0], clut, slot);
            b->op.x = (clut & 63) * 16, b->op.y = clut >> 6 & 511, b->op.w = 16, b->op.h = 1, b->op.data = &b->px[0][0];
        }
        if (slot || his) port_vram_wrap(first, &b->op);
        *lives = was;
        x += 0x24;
    }
}
