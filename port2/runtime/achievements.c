/* Achievements: the port's own list, modelled on the 32 trophies of Tomba! Special Edition (docs/ACHIEVEMENTS.md has
 * the source of each condition and how sure it is).
 *
 * Every condition is a fact of the game state the pause menu also shows: event flags (SCRIPT_FLAGS), item
 * quantities, the three exp levels, the max vitality.  The state is looked at once per vblank while a game is on
 * (GAME.totalTimePlayed != 0: it is 0 at the title screen until a game starts or a save is loaded); a condition must
 * hold for HOLD looks in a row before it counts, so a half-loaded save cannot unlock anything.
 *
 * Without Steam the achievements belong to the game being played (the user's wish, 2026-12-16): a new game starts
 * with none, loading a save gives what that save already earned without pop-ups, and nothing is written to disk.
 * Under Steam (TOMBI_STEAM_ACH) they are Steam's, for good: the unlocked list is the port's own file,
 * achievements.txt next to the memory cards (one "id unix-time" line each), mirrored to the bridge's file.
 *
 * Where Steam is not (Android, the plain PC port with --achievements) each unlock also shows the port's own pop-up
 * (runtime/ach_toast.c): Limited Run's official name in the game's language (ach_names.inc) and an icon drawn from the
 * player's disc (the event's or item's icon of the pause menu, runtime/panel_assets.c).  Under Steam (TOMBI_STEAM_ACH)
 * runtime/steam_win32.c shows it with Steam's own name and icon instead. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "port_runtime.h"
#include "panel_addrs.h"

#define G8(a) (*(unsigned char *)PORT_M0(a))
#define G32(a) (*(unsigned *)PORT_M0(a))
#define EV(i) G8(PV_SCRIPT_FLAGS + (i))
#define QTY(i) G8(PV_GAME_QTY + (i))
#define DONE(i) (EV(i) == 0xFF)

/* the 130 events of the pause menu's list (SUBSCREEN_EVENT_ORDER of D0SPSUB, value - 1; the overlay is only in memory
   while the menu is open, so the ids are repeated here) */
static const unsigned char menu_events[130] = {
    0,   2,   1,   9,   10,  13,  17,  14,  12,  168, 175, 176, 26,  46,  50,  49,  11,  56,  55,  51,  57,  53,
    174, 185, 29,  30,  172, 41,  34,  54,  171, 35,  78,  64,  8,   105, 102, 73,  77,  111, 183, 85,  79,  118,
    112, 153, 126, 123, 124, 125, 128, 156, 145, 80,  144, 159, 157, 160, 3,   166, 4,   5,   16,  65,  179, 20,
    21,  22,  181, 37,  187, 188, 189, 115, 25,  28,  173, 44,  27,  43,  38,  15,  39,  31,  86,  42,  58,  7,
    82,  170, 178, 104, 121, 133, 134, 36,  103, 150, 24,  62,  87,  88,  23,  113, 40,  114, 19,  182, 120, 33,
    116, 132, 161, 47,  90,  127, 119, 146, 63,  129, 177, 169, 151, 190, 191, 81,  135, 180, 167, 164};

enum { K_EVENT, K_ITEMS, K_BEADS, K_EXP, K_VITALITY, K_ALL_EVENTS, K_ALL, K_GAME_BIT, K_ROOM, K_REC, K_FRIENDS };
typedef struct {
    const char *id;       /* the name in achievements.txt: never change one */
    unsigned char kind;
    unsigned char a, b, c; /* K_EVENT: the event; K_ITEMS: up to three items, 0 ends; K_EXP: the colour 0..2;
                              K_GAME_BIT: the u32 at GAME + a, bit mask b; K_ROOM: area a, section b;
                              K_REC: bit a of the save's own record (rec.earned, below) */
} Ach;
static const Ach list[] = {
    {"fog", K_EVENT, 2},            /* Blow Away The Thick Fog */
    {"wise_man", K_EVENT, 1},       /* The 100 Year Old Wise Man */
    {"dwarf_language", K_EVENT, 13},
    {"frog", K_EVENT, 3},
    {"seven_dwarves", K_EVENT, 17},
    {"laugh", K_EVENT, 41},
    {"pout", K_EVENT, 42},
    {"power", K_EVENT, 73},         /* Civilized World */
    {"race", K_EVENT, 181},         /* Ready, Set, Go! */
    {"phoenix", K_EVENT, 35},
    {"animal_dash", K_GAME_BIT, 0x24, 0x40},   /* rewardAnimalDash: GAME.area00_eventControl |= 0x40 (the ability;
                                                  event 78 "Find Charles!" was a guess and did not come) */
    {"swim", K_EVENT, 8},
    {"dive", K_EVENT, 112},
    {"gold_medal", K_ITEMS, 89},
    {"golden_items", K_EVENT, 127},
    {"pants", K_ITEMS, 24, 28, 29}, /* Dashing, Flash, Jumping (the Normal Pants are there from the start) */
    {"math_beads", K_BEADS},        /* items 67..76, or event 126 (the beads are handed over) */
    {"pump_rocks", K_EVENT, 63},    /* Green Thumb */
    {"exp_red", K_EXP, 0},
    {"exp_green", K_EXP, 1},
    {"exp_blue", K_EXP, 2},
    {"vitality", K_VITALITY},
    {"all_events", K_ALL_EVENTS},
    {"pig_fire", K_EVENT, 34},      /* the pig rooms: x014 updateSectionClearController */
    {"pig_ghost", K_EVENT, 54},
    {"pig_mouse", K_EVENT, 111},
    {"pig_storm", K_EVENT, 30},
    {"pig_water", K_EVENT, 124},
    {"pig_forest", K_EVENT, 80},
    {"pig_jungle", K_EVENT, 85},
    {"pig_real", K_EVENT, 160},
    {"all", K_ALL},                 /* every one above (Steam's 31) */
    /* the port's own, after the platinum (Steam has none of them: their pop-up is the port's under Steam too) */
    {"tomba_club", K_REC, 20},       /* Tomba Club (secret): the three quarters that replaced the cut Village of
                                        Civilization towns visited, then back at the Y Crossing (the user, 2026-12-18;
                                        rec_look) */
    /* the user's ideas (2026-12-17): moments, not states of the game, so each is kept in the save (rec below) */
    {"speed_3h", K_REC, 0},          /* the Real Evil Pig captured with under 3 h on the save's clock */
    {"speed_2h", K_REC, 1},
    {"speed_1h15", K_REC, 2},        /* (secret) */
    {"fumes", K_REC, 3},             /* Running on Fumes: the Motocross Course won with the gauge nearly empty */
    {"bacon_fire", K_REC, 4},        /* Ten-Second Bacon: an Evil Pig beaten 10 s after the fight starts, unhurt */
    {"bacon_ghost", K_REC, 5},
    {"bacon_mouse", K_REC, 6},
    {"bacon_storm", K_REC, 7},
    {"bacon_water", K_REC, 8},
    {"bacon_forest", K_REC, 9},
    {"bacon_jungle", K_REC, 10},
    {"bacon_real", K_REC, 11},
    {"cant_touch", K_REC, 12},       /* Can't Touch This: the game beaten without losing any vitality */
    {"pigs_fly", K_REC, 13},         /* When Pigs Fly: 10 flying pigs of the Lava Caves bitten in a row in the air */
    {"by_numbers", K_REC, 14},       /* By the Numbers: the ten Math Beads found in their order */
    {"overflowing", K_REC, 15},      /* Overflowing: the three exp at 10 without ever using the Sacred Fish */
    {"leftovers", K_REC, 16},        /* Leftovers (secret): the two graffiti plaques read, the "2" of the Dwarf Forest and the
                                        "5" of the Haunted Mansion (runtime/leftovers.c) */
    {"bells", K_REC, 17},            /* For Whom the Bell Tolls: the four old men's bells all rung (port_ach_item_used) */
    {"no_save", K_REC, 18},          /* Signs? What Signs?: the game beaten and no save of it ever written */
    {"as_started", K_REC, 19},       /* Just As I Started: the game beaten with only the Blackjack and the Normal Pants */
    {"get_a_life", K_REC, 21},       /* Get a Life: 50 lives on the HUD (GAME.playerLives 51; 57 at most can be had) */
    {"friends", K_FRIENDS},          /* Proof of Friendship (the user, 2026-12-19): the four events Tomba! 2 reads from a
                                        Tomba! 1 save (its Mini Temple), whose characters it brings back: 1 The 100 Year
                                        Old Wise Man, 7 Hide and Go Seek (Yan), 14 A Lost Child, 103 The Cute Witch */
};
#define N ((int)(sizeof list / sizeof list[0]))
#define ALL_I 31   /* list[ALL_I] is the platinum: the ones before it are Steam's */
#include "ach_names.inc"   /* ACH_NAMES[N][6]: en fr de it es pt, in the order of list[] */
typedef char ach_names_rows_match[(int)(sizeof ACH_NAMES / sizeof ACH_NAMES[0]) == N ? 1 : -1];
#include "ach_desc.inc"   /* ACH_DESC[N][6]: en fr de it es pt */
typedef char ach_desc_rows_match[(int)(sizeof ACH_DESC / sizeof ACH_DESC[0]) == N ? 1 : -1];
#define HOLD 30
#define SETTLE (HOLD + 50)   /* looks after a game starts or a save is loaded (no Steam): what holds is not new */

static unsigned char got[N], hold[N];
static long long when[N];
static int loaded, fresh[N], nfresh;
extern const char *port_save_file(const char *base, char *out, int n);   /* shims/card.c */
static void mirror(void);

/* master: off unless --achievements or the Steam bridge's TOMBI_STEAM_ACH (main.c); the branch dev, where they are
   being tried, has them on (--no-achievements) */
int port_ach_off = 1;

/* Reads the unlocked achievements from their file. */
static void load(void) {
    char path[1100], id[64];
    long long t;
    FILE *f;
    loaded = 1;
    if (!(f = fopen(port_save_file("achievements.txt", path, sizeof path), "r"))) {
        mirror();
        return;
    }
    while (fscanf(f, "%63s %lld", id, &t) == 2)
        for (int i = 0; i < N; i++) if (!strcmp(id, list[i].id)) {
            got[i] = 1;
            when[i] = t;
        }
    fclose(f);
    mirror();
}
/* Writes the unlocked achievements to a file. */
static void write_list(const char *path) {
    FILE *f = fopen(path, "w");
    if (!f) {
        port_printf("[achievements] cannot write %s\n", path);
        return;
    }
    for (int i = 0; i < N; i++) if (got[i]) fprintf(f, "%s %lld\n", list[i].id, when[i]);
    fclose(f);
}
/* The Steam bridge (port2/steam/tomba_bridge.c, the Tomba.exe of a patched Steam install) names a file in
   TOMBI_STEAM_ACH: the same list is written there too (on start and on each unlock), and the bridge passes every id it
   finds to Steam.  Unlocks earned before, in the port's own file, reach Steam on the next start. */
static void mirror(void) {
    const char *m = getenv("TOMBI_STEAM_ACH");
    if (m && *m) write_list(m);
}
/* Saves the unlocked achievements. */
static void save(void) {
    char path[1100];
    write_list(port_save_file("achievements.txt", path, sizeof path));
    mirror();
}

#include "ach_record.inc"   /* rec: what the save remembers for them (K_REC), port_ach_card_read / _write */
/* runtime/leftovers.c: a moment the game reports itself */
void port_ach_rec_earn(int bit) {
    if (rec_ready) rec_earn(bit);
}
/* runtime/leftovers.c: graffiti plaque k read (0 the "2" of the Dwarf Forest, 1 the "5" of the Haunted Mansion; record
   flags 64 / 128); Leftovers once both are, in any order (the user, 2026-12-18) */
void port_ach_plaque_read(int k) {
    if (!rec_ready) return;
    rec[4] |= (unsigned char)(k ? RF_PLAQUE5 : RF_PLAQUE2);
    if ((rec[4] & (RF_PLAQUE2 | RF_PLAQUE5)) == (RF_PLAQUE2 | RF_PLAQUE5)) rec_earn(16);
}

/* Checks if the condition of an achievement is met. */
static int holds(int i) {
    const Ach *a = &list[i];
    switch (a->kind) {
    case K_EVENT: return DONE(a->a);
    case K_GAME_BIT:   /* PV_GAME_AREA = GAME + 0; (the Sacred Fish lends the animal dash while it is used) */
        return !FISH() && (G32(PV_GAME_AREA + a->a) & a->b) != 0;
    case K_ITEMS: return QTY(a->a) && (!a->b || QTY(a->b)) && (!a->c || QTY(a->c));
    case K_BEADS:
        if (DONE(126)) return 1;
        for (int k = 67; k <= 76; k++) if (!QTY(k)) return 0;
        return 1;
    case K_EXP:   /* stored 0..9, shown 1..10 (docs/ACHIEVEMENTS.md); the Sacred Fish lends 10 while it is used */
        return !FISH() && G8(PV_GCD_EXPLEV + a->a) >= 9;
    case K_REC: return rec_ready && (rec_earned() >> a->a & 1);
    case K_FRIENDS: return DONE(1) && DONE(7) && DONE(14) && DONE(103);
    case K_VITALITY: return G8(PV_GAME_MAXHEALTH) >= 16;
    case K_ALL_EVENTS:
        for (int k = 0; k < 130; k++) if (!DONE(menu_events[k])) return 0;
        return 1;
    case K_ALL:
        for (int k = 0; k < ALL_I; k++) if (!got[k]) return 0;
        return 1;
    case K_ROOM:   /* (in the room, its fade-in over: the area and section change while the old room fades out
                      and NOW LOADING shows, GAME.fade 1 / 2) */
        return G8(PV_GAME_AREA) == a->a && G8(PV_GAME_SECTION) == a->b && !G8(PV_GAME_FADE) && G8(PV_GVARS_LANDED);
    }
    return 0;
}

/* ---- the pop-up where Steam is not */
char port_ach_lang[8];   /* --ach-lang CODE: the pop-up's language when it is not the disc's (the launchers' testing
                            languages: pl, hy; they run as the English game) */
/* the column of ACH_NAMES (en fr de it es pt) and the title's language (ach_toast.c, Steam's names) for the game's
   language: --lang 0..8 = English, French, German, Italian, Dutch, Spanish, Portuguese, Swedish, Danish; Steam has the
   names in English for Dutch, Swedish and Danish (and the testing languages) */
static int name_col(const char **title_lang) {
    static const signed char col[9] = { 0, 1, 2, 3, 0, 4, 5, 0, 0 };
    static const char *const tl[9] = { "english", "french", "german", "italian", "dutch", "spanish", "portuguese",
                                       "swedish", "danish" };
    extern int port_lang;
    int l = PORT_VERSION_USA || port_lang < 0 || port_lang > 8 ? 0 : port_lang;
    *title_lang = tl[l];
    if (!strcmp(port_ach_lang, "pl")) *title_lang = "polish";
    return col[l];
}
/* Name of an achievement in the game's language. */
const char *port_ach_name(int i) {
    const char *tl;
    return i >= 0 && i < N ? ACH_NAMES[i][name_col(&tl)] : "";
}
/* the icon: an event's (or for the pants an item's) icon of the pause menu, from the disc (panel_assets.c), on a dark
   square; the achievements that are no event take the event icon that tells of the same thing */
#include "panel_assets.h"
#include "ach_sound.inc"   /* ach_sound_render: the pop-up's sound, from the disc */
static int icon_of(int i, int *item) {
    static const struct {
        const char *id;
        unsigned char ev;
    } other[] = {
        { "animal_dash", 78 },    /* Find Charles! (Charles himself) */
        { "gold_medal", 135 },    /* I Want a Gold Medal (the medal) */
        { "math_beads", 126 },    /* The 10 Math Beads (bead 1) */
        { "exp_red", 58 },        /* Red Hidden Power */
        { "exp_green", 129 },     /* Green Hidden Power */
        { "exp_blue", 90 },       /* Blue Hidden Power */
        { "vitality", 87 },       /* Delicious Knowledge (the fruit) */
        { "all_events", 185 },    /* Precious Treasure (the chest) */
        { "all", 175 },           /* The Greatest Smile (Tomba's face) */
    };
    const Ach *a = &list[i];
    *item = 0;
    for (int k = 0; k < (int)(sizeof other / sizeof other[0]); k++)
        if (!strcmp(a->id, other[k].id)) return other[k].ev;
    if (a->kind == K_EVENT) return a->a;
    if (a->kind == K_ITEMS) return *item = 1, a->a == 24 ? 28 : a->a;   /* (the pants: the Flash Pants, item 28) */
    return -1;
}
#define ICON_BG 0xFF081C40u   /* (0xAABBGGRR) a dark brown, the pop-up's edge darkened */
#define ICON_K 4              /* every texel ICON_K x ICON_K: the pop-up averages the area under each of its pixels */
#define IC 32                 /* the drawing canvas, game pixels */
static int icon_side;
/* Gives the icon of an achievement from the game's own item icons. */
static unsigned char *icon_rgba(int i) {
    static unsigned cv[IC * IC];
    static unsigned char out[IC * ICON_K * IC * ICON_K * 4];
    static short st[IC * IC];
    unsigned *saved_cv = pa_cv;
    int saved[6] = { pa_cw, pa_ch, pa_clip_x0, pa_clip_y0, pa_clip_x1, pa_clip_y1 }, item, n, ok = 1;
    int x0 = IC, y0 = IC, x1 = -1, y1 = -1, c, ox, oy;
    pa_init();
    if (!pa_ok || (n = icon_of(i, &item)) < 0) return 0;
    memset(cv, 0, sizeof cv);
    pa_cv = cv, pa_cw = pa_ch = IC, pa_clip_x0 = pa_clip_y0 = 0, pa_clip_x1 = pa_clip_y1 = IC;
    if (item) pa_item_icon(4, 4, n, 0);
    else ok = pa_event_icon(2, 2, n, PA_OUTLINE);
    pa_cv = saved_cv, pa_cw = saved[0], pa_ch = saved[1], pa_clip_x0 = saved[2], pa_clip_y0 = saved[3],
    pa_clip_x1 = saved[4], pa_clip_y1 = saved[5];
    if (!ok) return 0;
    if (item) {
        /* an item icon sits in the inventory's box (a light frame round a dark cell): keep the 12 x 12 inside, and
           take away the cell's colour where it touches the edge (a flood from the border) */
        unsigned bgc;
        int sp = 0;
        for (int y = 0; y < IC; y++)
            for (int x = 0; x < IC; x++)
                if (x < 6 || x >= 18 || y < 6 || y >= 18) cv[y * IC + x] = 0;
        bgc = cv[6 * IC + 6];
        for (int k = 6; k < 18; k++) {
            int e[4] = { 6 * IC + k, 17 * IC + k, k * IC + 6, k * IC + 17 };
            for (int j = 0; j < 4; j++) if (cv[e[j]] == bgc && sp < IC * IC) st[sp++] = (short)e[j], cv[e[j]] = 1;
        }
        while (sp > 0) {
            int p = st[--sp], x = p % IC, y = p / IC, nb[4] = { p - 1, p + 1, p - IC, p + IC };
            int okn[4] = { x > 6, x < 17, y > 6, y < 17 };
            cv[p] = 0;
            for (int j = 0; j < 4; j++)
                if (okn[j] && cv[nb[j]] == bgc && sp < IC * IC) cv[nb[j]] = 1, st[sp++] = (short)nb[j];
        }
    }
    /* the drawn texels' box, centred in a square with a 2-texel margin */
    for (int y = 0; y < IC; y++)
        for (int x = 0; x < IC; x++)
            if (cv[y * IC + x] >> 24) {
                if (x < x0) x0 = x;
                if (x > x1) x1 = x;
                if (y < y0) y0 = y;
                if (y > y1) y1 = y;
            }
    if (x1 < 0) return 0;
    c = (x1 - x0 > y1 - y0 ? x1 - x0 : y1 - y0) + 1 + 4;
    if (c < 16) c = 16;   /* (a small icon is not blown up past the others) */
    ox = x0 - (c - (x1 - x0 + 1)) / 2;
    oy = y0 - (c - (y1 - y0 + 1)) / 2;
    icon_side = c * ICON_K;
    for (int y = 0; y < icon_side; y++)
        for (int x = 0; x < icon_side; x++) {
            int sx = ox + x / ICON_K, sy = oy + y / ICON_K;
            unsigned p = sx >= 0 && sx < IC && sy >= 0 && sy < IC ? cv[sy * IC + sx] : 0;
            unsigned char *o = out + ((size_t)y * icon_side + x) * 4;
            if (!(p >> 24)) p = ICON_BG;
            o[0] = (unsigned char)p, o[1] = (unsigned char)(p >> 8), o[2] = (unsigned char)(p >> 16), o[3] = 255;
        }
    return out;
}
void port_ach_sound_make(void) {   /* the sound, made once from the disc unless --toast-sound gave one */
    static int sound_made;
    if (!sound_made) {
        extern int port_toast_has_sound(void);
        extern void port_toast_sound_set(short *pcm, unsigned frames, unsigned rate);
        unsigned fr = 0;
        short *pcm;
        sound_made = 1;
        if (!port_toast_has_sound() && (pcm = ach_sound_render(&fr))) port_toast_sound_set(pcm, fr, AS_RATE);
    }
}
/* Shows the port's own pop-up for an achievement. */
static void own_popup(int i) {
    extern void port_toast_push(const char *title, const char *name, const unsigned char *icon, int iw, int ih);
    extern const char *port_toast_title(const char *steam_lang);
    const char *tl;
    int col = name_col(&tl);
    extern int port_lg_has_all(const char *text);
#ifdef __3DS__
    unsigned char *icon = 0;   /* (the 3DS draws the panel in a worker thread: the icon canvas is not ours there) */
    const unsigned char *art = 0;
#else
    extern const unsigned char *port_ach_art(int i);
    const unsigned char *art = port_ach_art(i);   /* (runtime/ach_icons.c: the picture like Steam's) */
    unsigned char *icon = art ? 0 : icon_rgba(i);
#endif
    port_ach_sound_make();
    /* under the name its description (the user, 2026-12-17: instead of "Achievement unlocked!") */
    const char *desc = ACH_DESC[i][col];
    (void)tl;
    if (!port_lg_has_all(desc)) desc = ACH_DESC[i][0];   /* (letters the pop-up's font lacks) */
    if (art) port_toast_push(desc, ACH_NAMES[i][col], art, 128, 128);
    else port_toast_push(desc, ACH_NAMES[i][col], icon, icon ? icon_side : 0, icon ? icon_side : 0);
}

/* once per vblank (shims/gpu.c) */
static unsigned last_time;   /* the GAME clock at the last look (port_ach_restored moves it with a rewind) */
void port_ach_vblank(void) {
    static int env_seen, steam, settle = SETTLE;
    int changed = 0;
    extern void port_ach_icons_tick(void);
    port_ach_icons_tick();   /* (--ach-icons-dump) */
    extern void port_ach_scenes_tick(void);
    port_ach_scenes_tick();   /* (--ach-scenes-make) */
    extern int port_ach_scenes_making(void);
    if (port_ach_scenes_making() && !getenv("TOMBI_ACH_SCENES_ACH")) return;   /* (the env: a scene with the
                                                                                    achievements on, for videos) */
    if (!env_seen) {   /* a game started by the Steam bridge has them on */
        const char *m = getenv("TOMBI_STEAM_ACH");
        env_seen = 1;
        if (m && *m) port_ach_off = 0, steam = 1;
    }
    if (PORT_VERSION_JP) return;   /* panel_addrs.h has no JP column yet */
    unsigned t = G32(PV_GAME_TIME);
    rec_tick(t);   /* (also with the achievements off: the save keeps its record right for when they are on) */
    if (port_ach_off) return;
    if (steam && !loaded) load();
    /* Without Steam they belong to the game being played (the user's wish, 2026-12-16): back at the title, or when
       the play time jumps (another save loaded), the list starts again and what the game already holds is taken
       quietly during the first SETTLE looks; only what is earned after that shows the pop-up. */
    if (!t || t < last_time || t > last_time + 25) {
        memset(hold, 0, sizeof hold);
        if (!steam) memset(got, 0, sizeof got), nfresh = 0;
        settle = SETTLE;
    }
    last_time = t;
    if (!t) return;
    for (int i = 0; i < N; i++) {
        if (got[i]) continue;
        if (!holds(i)) {
            hold[i] = 0;
            continue;
        }
        if (++hold[i] < HOLD) continue;
        got[i] = 1;
        if (!steam && settle) continue;   /* already earned in this game */
        when[i] = (long long)time(NULL);
        if (nfresh < N) fresh[nfresh++] = i;
        changed = 1;
        port_printf("[achievements] unlocked: %s\n", list[i].id);
        if (!steam || i >= ALL_I) own_popup(i);   /* (Steam shows its own; the port's are the port's) */
    }
    if (settle) settle--;
    if (changed && steam) save();
}

/* the rewind action (runtime/rewind.c): a state was put back; the GAME clock went back with it, which is not another
   save loaded: what was earned stays earned, the moments start looking again from here */
void port_ach_restored(void) {
    if (PORT_VERSION_JP) return;
    unsigned t = G32(PV_GAME_TIME);
    last_time = t;
    rec_restored(t);
}

/* for whoever shows them */
int port_ach_count(void) { return N; }
/* Short name of an achievement. */
const char *port_ach_id(int i) { return i >= 0 && i < N ? list[i].id : ""; }
/* Checks if an achievement is unlocked. */
int port_ach_unlocked(int i) {
    return i >= 0 && i < N && got[i];
}
/* the secret ones (the achievements screen shows them locked in black, not grey: the user, 2026-12-17) */
/* the port's own, made from nothing (the ones after the platinum; Steam has the 31 before it): darker while locked,
   their description hidden until Square (ach_menu.c; the user, 2026-12-18; the platinum is not one of them: it may be
   seen as it is) */
int port_ach_own(int i) { return i > ALL_I && i < N; }
/* Checks if an achievement is hidden until it is unlocked. */
int port_ach_secret(int i) {
    const char *id = port_ach_id(i);
    return !strcmp(id, "tomba_club") || !strcmp(id, "speed_1h15") || !strcmp(id, "leftovers");
}
/* the next one unlocked since the last call, -1 when there is none (for the on-screen notice) */
int port_ach_pop_fresh(void) {
    int i;
    if (!nfresh) return -1;
    i = fresh[0];
    memmove(fresh, fresh + 1, (size_t)--nfresh * sizeof fresh[0]);
    return i;
}

/* ---- for the achievements screen (runtime/ach_menu.c) */
const char *port_ach_desc(int i) {
    const char *tl;
    return i >= 0 && i < N ? ACH_DESC[i][name_col(&tl)] : "";
}
/* the icon the pop-up shows: an event's (item 0) or an item's (item 1); -1: none */
/* the index in list[] of an achievement's id (achievements.txt's name), -1 if none */
int port_ach_index(const char *id) {
    for (int i = 0; i < N; i++)
        if (!strcmp(list[i].id, id)) return i;
    return -1;
}
/* Icon of an achievement, and the item it comes from. */
int port_ach_icon(int i, int *item) {
    *item = 0;
    return i >= 0 && i < N ? icon_of(i, item) : -1;
}
/* how far the game is: *cur of *max (max 0: not a count); *ev: the event that tells of it (-1: none) and *st its state,
   0 not started, 1 started, 2 completed */
void port_ach_progress(int i, int *cur, int *max, int *ev, int *st) {
    const Ach *a = &list[i];
    int n = 0;
    *cur = *max = 0;
    *ev = -1;
    *st = 0;
    if (i < 0 || i >= N || port_ach_off || PORT_VERSION_JP) return;
    switch (a->kind) {
    case K_EVENT: *ev = a->a; break;
    case K_ITEMS:
        if (a->b) {   /* the pants: the three to find and the Normal Pants (32) the game starts with */
            n = !!QTY(32) + !!QTY(a->a) + !!QTY(a->b) + !!QTY(a->c);
            *cur = n, *max = 4;
        } else if (a->a == 89) *ev = 135;   /* the Gold Medal: "I Want a Gold Medal" */
        break;
    case K_BEADS:
        if (DONE(126)) n = 10;
        else for (int k = 67; k <= 76; k++) n += !!QTY(k);
        *cur = n, *max = 10, *ev = 126;
        break;
    case K_EXP: *cur = G8(PV_GCD_EXPLEV + a->a) + 1, *max = 10; break;
    case K_VITALITY: *cur = G8(PV_GAME_MAXHEALTH), *max = 16; break;
    case K_ALL_EVENTS:
        for (int k = 0; k < 130; k++) n += DONE(menu_events[k]);
        *cur = n, *max = 130;
        break;
    case K_ALL:
        for (int k = 0; k < ALL_I; k++) n += got[k];
        *cur = n, *max = ALL_I;
        break;
    case K_REC:
        if (a->a == 14 && rec_ready) *cur = rec_beads(), *max = 10;   /* (By the Numbers: the beads so far in order) */
        break;
    case K_GAME_BIT: case K_ROOM: break;
    }
    if (*cur > *max) *cur = *max;
    if (*ev >= 0) *st = DONE(*ev) ? 2 : EV(*ev) ? 1 : 0;
}
/* Checks if the achievements are off. */
int port_ach_is_off(void) { return port_ach_off || PORT_VERSION_JP; }
