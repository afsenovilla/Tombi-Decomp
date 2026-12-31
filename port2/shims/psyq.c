/* Psy-Q library replacements (carried over from port/shims/psyq.c to the native-pointer port: function pointers
 * are native, the scratchpad and the task table are the data-image arrays).
 * Grouped like the Psy-Q libraries: libapi (BIOS: events, threads, critical sections), libetc (VSync, callbacks),
 * libgpu (VRAM transfers, ordering tables, environments), libgte (matrix helpers on the software GTE), libcd (sector
 * reads from the user's disc image), libspu/libsnd (silent stubs; the memory card is card.c, the MDEC is mdec.c).
 * Every function here has the name of the Psy-Q unit it replaces, so gen2.py generates no stub for it. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <dirent.h>
#ifdef _WIN32
#define fseeko fseeko64
#define ftello ftello64
#endif
#include "port_runtime.h"
#include "port_chd.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef short s16;
typedef int s32;
typedef unsigned int u32;
typedef struct { s16 x, y, w, h; } RECT;
#ifdef __wasm__
#include <string.h>          /* (wasm32: size_t is unsigned long) */
#else
void *memcpy(void *d, const void *s, unsigned int n);
#endif
typedef struct {
    s16 m[3][3];
    s32 t[3];
} MATRIX;
typedef struct { s32 vx, vy, vz, pad; } VECTOR;
typedef struct { s16 vx, vy, vz, pad; } SVECTOR;

/* ================================================================== libapi / libetc */
/* OpenEvent(RCntCNT3 / VBlank, ...) handler: the game's vblankHandler (set in card.c) */
void *port_vsync_event_fn;
static void (*vsync_cb)(void);
int port_frame;
int port_max_frames;
static unsigned long long vblank_epoch_us;   /* absolute schedule: vblank n is due at epoch + n * 1e6 / hz */
static unsigned vblank_n;
int port_stall_frame, port_stall_ms;             /* --stall FRAME:MS (test hook): sleep MS ms before that vblank */
/* --show-fps: log the measured vblank rate every second; 2: with a histogram of the inter-vblank intervals */
int port_show_fps;
/* the fps line's breakdown (port_prof_draw_us: gpu.c) */
unsigned long long port_prof_wait_us, port_prof_present_us, port_prof_panel_us, port_prof_sound_us;
/* ms buckets: <10,10-14,15-17,18-19,20-21,22-24,25-29,30-39,40-59,60-99,100-199,>=200 */
static unsigned vb_hist[12];
static unsigned long long vb_last_us, vb_max_us;
static unsigned long long vb_total_n, vb_total_t0;
/* Which bar of the table a frame time belongs to. */
static int vb_bucket(unsigned long long us) {
    unsigned ms = (unsigned)((us + 500) / 1000);   /* nearest ms */
    return ms < 10 ? 0 : ms < 15 ? 1 : ms < 18 ? 2 : ms < 20 ? 3 : ms < 22 ? 4 : ms < 25 ? 5 : ms < 30 ? 6
           : ms < 40 ? 7 : ms < 60 ? 8 : ms < 100 ? 9 : ms < 200 ? 10 : 11;
}
static const char *const vb_names[12] = { "<10", "10-14", "15-17", "18-19", "20-21", "22-24", "25-29", "30-39",
                                          "40-59", "60-99", "100-199", ">=200" };
/* Writes the table of frame times to the log. */
static void vb_hist_print(const char *when) {
    char line[320];
    int n = 0;
    for (int i = 0; i < 12; i++) if (vb_hist[i]) {
        const char *s = vb_names[i];
        while (*s && n < 300) line[n++] = *s++;
        line[n++] = ':';
        unsigned v = vb_hist[i];
        char b[12];
        int k = 0;
        do {
            b[k++] = '0' + v % 10;
            v /= 10;
        } while (v);
        while (k && n < 300) line[n++] = b[--k];
        line[n++] = ' ';
    }
    line[n] = 0;
    port_printf("[port] vblank intervals (ms:count) %s: %s max %d.%d ms\n", when, line, (int)(vb_max_us / 1000),
                (int)(vb_max_us / 100 % 10));
    for (int i = 0; i < 12; i++) vb_hist[i] = 0;
    vb_max_us = 0;
}
/* the normal exit (frame limit reached, viewer closed): the pacing summary and the tally of emulated low accesses
   (a non-zero count on Windows means a KUSEG idiom the mask rewrite does not know: see "Windows build" in PORT.md) */
void port_pacing_report(void) {
    if (port_realtime && vb_total_n > 1) {
        unsigned long long t = port_time_us() - vb_total_t0;
        if (t)
            port_printf("[port] paced: %llu vblanks in %llu.%03llu s = %llu.%02llu vblank/s overall\n", vb_total_n,
                        t / 1000000ull, t / 1000 % 1000, vb_total_n * 1000000ull / t,
                        vb_total_n * 100000000ull / t % 100);
        if (port_show_fps >= 2) vb_hist_print("at exit");
    }
}
int port_realtime = 0;               /* 0 = run as fast as possible (headless), 1 = paced at port_hz */
/* vblanks per second when paced: 50 (PAL, default) or 60 (--hz 60; the NTSC versions' default) */
int port_hz = PORT_DEFAULT_HZ;
extern int port_hfr_fps;
/* The 60 Hz mode (docs/PORT.md "60 Hz mode"): the PAL game logic is the NTSC logic frame for frame, so --hz 60 plays at
 * the US/JP speed; the one PAL change for 50 Hz is the play-time clock (GAME.totalTimePlayed counts gameplay frames and
 * the PAL builds divide it by 50 * 60 / 50 * 3600: memCardDrawPlayTime, D0SPSUB2 0x800E999C, the ending's x013
 * updateSceneSequence; the US build divides by 60). Called by the five counters (gameplayMainHandler,
 * areaMode2/4/5/6Handler, #ifdef PORT2): at 60 Hz the counter skips every sixth tick, so it stays in 1/50 s: the PAL
 * screens show real time and a save keeps the same units whichever rate it was played at. */
int port_play_time_tick(void)
{
    static int n;
    if (port_hz != 60 || !PORT_VERSION_PAL50) return 1;      /* (an NTSC version counts 1/60 s natively) */
    if (++n < 6) return 1;
    n = 0;
    return 0;
}

/* Calls a function given by its address in the original game. */
static void call_psx(void *fn) { ((void (*)(void))fn)(); }

/* --poke FRAME:ADDR:VALUE[:SIZE]: write RAM at the start of vblank FRAME (test setups, e.g. the debug area select
   flag 0x1F8001B4); ADDR and VALUE in hex, SIZE 1, 2 or 4 bytes (default 1).  ADDR may also be NAME[+OFF]
   (GAME+C, SCRIPT_FLAGS, IS_DEBUG_MODE_ENABLED: port_addr_of_name), the field's address in this build's release.
   --poke-every INTERVAL:ADDR:VALUE[:SIZE]: the same every INTERVAL vblanks (mods: infinite lives / vitality);
   stored as a negative frame.  A FRAME of gN counts from the first vblank of gameplay (the first area overlay load,
   after the new game's initGameConfig): the launcher's start-of-game mods, whenever the player starts. */
static struct {
    int frame, size, count, ingame;
    u32 addr, value;
} pokes[32];
static int game_start_frame = -1;
extern int port_in_game;
static int n_pokes;
/* Reads a hexadecimal number. */
static u32 hexval(const char **p) {
    u32 v = 0;
    const char *h = *p;
    if (h[0] == '0' && (h[1] | 32) == 'x') h += 2;
    for (; (*h >= '0' && *h <= '9') || ((*h | 32) >= 'a' && (*h | 32) <= 'f'); h++)
        v = v * 16 + (*h <= '9' ? *h - '0' : (*h | 32) - 'a' + 10);
    *p = h;
    return v;
}
/* the retail data names the --poke forms NAME[+OFF] accept: their address in the version this build runs
   (gen/version/port_version.h, port/tools/portver.py), so a launcher's mods write the same field in every release */
unsigned int port_addr_of_name(const char *n, int len) {
    static const struct {
        const char *name;
        u32 addr;
    } names[] = {
        {"GAME", PORT_A_GAME}, {"GVARS", PORT_A_GVARS}, {"PLAYER", PORT_A_PLAYER}, {"SCRIPT_FLAGS", PORT_A_SCRIPT_FLAGS},
        {"IS_DEBUG_MODE_ENABLED", PORT_A_IS_DEBUG_MODE_ENABLED}};
    for (unsigned i = 0; i < sizeof names / sizeof names[0]; i++)
        if ((int)strlen(names[i].name) == len && !memcmp(names[i].name, n, len)) return names[i].addr;
    return 0;
}
/* ADDR of a --poke: hex (8009C960), or NAME[+HEXOFF] (GAME+C) for a name of port_addr_of_name; *ok = 0 if unknown */
static u32 poke_addr(const char **p, int *ok) {
    const char *s = *p,
               *e = s;
    int named = 0;
    while ((*e >= '0' && *e <= '9') || ((*e | 32) >= 'a' && (*e | 32) <= 'z') || *e == '_') {
        if (((*e | 32) >= 'g' && (*e | 32) <= 'z' && !(e == s + 1 && *s == '0' && (*e | 32) == 'x')) || *e == '_')
            named = 1;
        e++;
    }
    *ok = 1;
    if (!named) return hexval(p);
    u32 a = port_addr_of_name(s, (int)(e - s));
    if (!a) {
        port_printf("[port] --poke: unknown name %.*s (ignored)\n", (int)(e - s), s);
        *ok = 0;
    }
    if (*e == '+') {
        e++;
        a += hexval(&e);
    }
    *p = e;
    return a;
}
/* Adds a value to write to memory at a frame, once or every few frames (--poke). */
void port_poke_add_every(const char *s, int every) {
    if (n_pokes == 32) return;
    int f = 0, ok;
    pokes[n_pokes].ingame = !every && *s == 'g';
    if (pokes[n_pokes].ingame) s++;
    while (*s >= '0' && *s <= '9') f = f * 10 + *s++ - '0';
    if (*s++ != ':') return;
    pokes[n_pokes].frame = every ? -(f > 0 ? f : 1) : f;
    pokes[n_pokes].addr = poke_addr(&s, &ok);
    if (!ok) return;
    if (*s++ != ':') return;
    pokes[n_pokes].value = hexval(&s);
    pokes[n_pokes].size = *s == ':' ? s[1] - '0' : 1;
    pokes[n_pokes].count = 1;
    if (*s == ':') {
        s += 2;
        if (*s == 'x') {
            int c = 0;
            s++;
            while (*s >= '0' && *s <= '9') c = c * 10 + *s++ - '0';
            if (c > 0) pokes[n_pokes].count = c;
        }
    }
    n_pokes++;
}
/* Adds a value to write to memory at a frame (--poke). */
void port_poke_add(const char *s) { port_poke_add_every(s, 0); }
/* --dump-ram FRAME:PATH: write the 2 MB of RAM, then the 1 KB scratchpad, at the start of vblank FRAME */
static int dump_ram_frame;
static const char *dump_ram_path;
/* Adds a frame at which the memory is saved to a file. */
void port_dump_ram_add(const char *s) {
    int f = 0;
    while (*s >= '0' && *s <= '9') f = f * 10 + *s++ - '0';
    if (*s++ != ':') return;
    dump_ram_frame = f;
    dump_ram_path = s;
}
static void dump_ram(void) {      /* the 2 MB of RAM in retail order, then the 1 KB scratchpad (pointers are native) */
    FILE *f = fopen(dump_ram_path, "wb");
    if (!f) {
        port_printf("[port] cannot write %s\n", dump_ram_path);
        return;
    }
    for (u32 a = 0x80000000u; a < 0x80200000u; a += 0x400) fwrite(port_ram_ptr(a), 1, 0x400, f);
    fwrite(port_scratch, 1, 0x400, f);
    fclose(f);
}
/* --menu FRAME:N (debug): open the in-game menu screen N at that vblank as the save point / pause menu would
   (4 = save, 5 = load), if the game task is in plain gameplay then */
static int menu_frame, menu_id;
/* Adds a frame at which the game's menu is opened (tests). */
void port_menu_add(const char *s) {
    int f = 0;
    while (*s >= '0' && *s <= '9') f = f * 10 + *s++ - '0';
    if (*s++ != ':') return;
    menu_frame = f;
    menu_id = 0;
    while (*s >= '0' && *s <= '9') menu_id = menu_id * 10 + *s++ - '0';
}
/* Opens the game's menu from the command line (tests). */
static void menu_open(void) {
    extern void openMenuScreen(short), gameMainTask(void);
    u32 task = 0;
    for (int i = 0; i < 3; i++) {                   /* the task table: the entry running gameMainTask */
        u8 *t = (u8 *)port_hiram + i * 0x70;
        u32 entry = *(u32 *)(t + 0xC);
        if (entry == (u32)gameMainTask) {
            task = (u32)t;
            break;
        }
    }
    if (!task) {
        port_printf("[port] --menu: gameMainTask is not running\n");
        return;
    }
    u16 *w = (u16 *)(task + 0x48);
    if (w[0] != 1 || w[1] != 1 || w[2] == 3) {
        port_printf("[port] --menu: task state %d/%d/%d is not gameplay, skipped\n", w[0], w[1], w[2]);
        return;
    }
    u32 saved = SPAD32(0x1D4);                /* TASK_C: openMenuScreen works on the current task */
    SPAD32(0x1D4) = task;
    openMenuScreen((short)menu_id);
    SPAD32(0x1D4) = saved;
    port_printf("[port] frame %d: menu screen %d opened\n", port_frame, menu_id);
}
/* --title FRAME:ID[:start|:done] (debug): spawn the event title banner of event ID of the current area at that frame,
   as an event start would (spawnEventTitle = FUN_8005aa74; the letters' layout lists are language data: --lang tests).
   ID may be 0xNN.  With ":start" the whole "event received" sequence runs: the event's flag is cleared and
   setEventStarted(ID, 0, 0) plays banner, sub-screen message, jingle (sfx 0x2A) and icon, as a script would; with
   ":done"
   the title is spawned as setEventComplete does (completed = 1: the letters regroup into the "completed" banner).
   It runs from the game loop (port/fixes.txt gameMainTask -> port_title_tick), not from the vblank: spawning the
   banner objects in the middle of a frame corrupted the object lists (side-view areas crashed in drawPlayerSprite). */
static int title_frame, title_id, title_start, title_due, movie_frame, movie_id;
/* Test aid: adds an event title to show at a frame ("FRAME:..."). */
void port_title_add(const char *s) {
    int f = 0;
    while (*s >= '0' && *s <= '9') f = f * 10 + *s++ - '0';
    if (*s++ != ':') return;
    title_frame = f;
    title_id = (int)strtol(s, (char **)&s, 0);
    title_start = !strcmp(s, ":start") ? 1 : !strcmp(s, ":done") ? 2 : 0;
}
/* Event titles of the rebuilt Civilization towns (--civ-test; port/fixes.txt spawnEventTitle).  The MAIN0 table that
   maps event -> title text (0x80080410) has 0xFF for the events the cut towns start with no title of their own: the
   engine then draws text 1 ("!!!DUMMYCUBE!!!") with the shared 17-letter placeholder layout, whose last records read
   past the text (glyph 0xFFF: a wild sprite copy in acquireSpriteSlot).  Event 0x4C ("The Black Water", started by the
   Iron Town scene npcSet0FSceneStep1) still has its title on the disc: CFNT999 text 90, which no event points to; only
   its link and its layout list were cut.  This rebuilds the link and a layout list (letters 20 px apart, a space 10 px,
   lines 28 px apart, centred, as tools/title_layout.py measures them) sized to the text actually drawn. */
#include "port_event_titles.h"
int port_civ_title_civ;                            /* set by the spawnEventTitle hook: in a rebuilt town */
static signed char civ_title_recs[64 * 4 + 4];
/* word lengths of text 90 per language (BFGIHSPWD), '/' = line break */
static const char *const civ_title90[9] = {
    "3 5/5", "3 5/10", "14/6", "8/10/4", "8/6 5", "10 2/4 5", "10 2/4 5", "6 1/12", "6 3/3 5 4" };
/* Text of an event that only the port adds; 0 for the game's own events. */
signed char *port_civ_title(int event_id, unsigned char **src, signed char *p) {
    extern unsigned char D_80080410[];
    extern int port_lang;
    unsigned char *base = *(unsigned char **)((unsigned char *)port_scratch + 0x39C);
    int idx = D_80080410[event_id],
        n = 0,
        k,
        n_lines = 0,
        line_end[8],
        gaps[64],
        j;
    const char *word_list = 0;
    int li = port_lang >= 0 && port_lang < 9 ? port_lang : 0,
        civ;
    if (!base || idx != 0xFF) return p;               /* a real title: the engine's own list */
    civ = port_civ_title_civ;
    /* port-only titles (--cut-content / --civ-test): 0x4C -> text 90, 0x53 -> text 126 (both unreferenced on the disc),
       the others translated from the Japanese per-area lists (tools/port_event_titles.py, notes/secrets.md) */
    if (event_id == 0x4C) {
        idx = 90;
        word_list = civ_title90[li];
    } else if (event_id == 0x53) {
        idx = 126;
        word_list = li == 0 ? "3 5/5 3" : li == 5 ? "5/7" : 0;
    } else {
        for (k = 0; k < PORT_ET_N; k++) if (port_et_events[k] == event_id && port_et_tab[li][k].w) break;
        if (k < PORT_ET_N) {
            *src = (unsigned char *)port_et_tab[li][k].w;
            word_list = port_et_tab[li][k].lay;
            idx = -1;
        } else if (!civ) return p;                      /* outside the rebuilt towns: the engine as it was */
        else idx = 1;
    }
    if (idx >= 0) {
        unsigned char *off = base + *(unsigned short *)(base + 8);
        *src = off + *(unsigned short *)(off + idx * 2);
    }
    while (n < 64 && ((unsigned short *)*src)[n] != 0xFFFF) n++;
    if (!n) return 0;
    for (k = 0; k < n; k++) gaps[k] = 0;
    if (word_list) {                                  /* the language's words, if their letters add up to the text */
        int word, total = 0, word_len[64], n_words = 0, breaks[64];
        for (const char *c = word_list; *c; ) {
            word = 0;
            while (*c >= '0' && *c <= '9') word = word * 10 + *c++ - '0';
            breaks[n_words] = *c == '/';
            word_len[n_words++] = word;
            total += word;
            if (*c) c++;
        }
        if (total == n) {
            for (j = 0, k = 0; j < n_words; j++) {
                if (j && !breaks[j - 1]) gaps[k] = 1;
                if (j && breaks[j - 1]) line_end[n_lines++] = k;
                k += word_len[j];
            }
        }
    }
    if (!n_lines && n > 11) line_end[n_lines++] = (n + 1) / 2;        /* no word list: two halves */
    line_end[n_lines] = n;
    {
        int start = 0, r = 0, o = 0;
        for (int li = 0; li <= n_lines; li++) {
            int end = line_end[li],
                width = 0;
            for (k = start; k < end; k++) width += 2 + (k > start ? gaps[k] : 0);
            int col = -(width / 2),
                row = -2 * (n_lines - li) + (n_lines ? 0 : 0);
            for (k = start; k < end; k++, r++) {
                if (k > start) col += gaps[k];
                int f = r < 6 ? 0x80 | r : 2 + r * 4 / n;
                if ((f & 0xF) > 5) f = 5;
                civ_title_recs[o++] = 0;
                civ_title_recs[o++] = col;
                civ_title_recs[o++] = row;
                civ_title_recs[o++] = f;
                col += 2;
            }
            start = end;
        }
        civ_title_recs[o] = -1;
    }
    port_printf("[port] civ: event 0x%02X title from text %d (%d letters, %d lines)\n", event_id, idx, n, n_lines + 1);
    return civ_title_recs;
}
/* Free-form event titles (port only; docs/PORT.md "Free-form event titles").  spawnEventTitle makes one tile per record
   of the title's layout list (overlay data, fixed size: a translation could not be longer than the original) and the
   "completed" banner from two tables of the executable (K letters, padded with tiles to only 6 in MAIN0's code, so
   "¡SUPERADO!" lost its last letters, and the padded tiles that came from the hidden row 40 had not settled when they
   stopped: "DO" a few px low).  The port lays the tiles out itself:
   - title: the letters of the text.  A text longer than its list carries a layout tail after its letters (written by
     tools/text_core.py: 0xFFF1, then one word per letter after the first: spaces before it, 0x100 = line break);
     without one the list gives the places (its hidden records, row >= 40, are no letters).  Lines are centred, a letter
     is 20 px, a space 10 px, lines 28 px apart upwards from the origin, and a line wider than 310 px wraps at its
     spaces.
   - banner (completed = 1): CFNT999 text 0 when it carries a tail (longer than the tables), else the tables' shown
     entries; always one baseline (y 0), centred.  As many tiles as the longer of the two; a tile without a title letter
     is the original's padding tile (type 2, starts at the origin), one without a banner letter leaves the screen.
   out: PORT_TT_N shorts per tile (see the enum); returns the number of tiles. */
enum { TT_G, TT_X, TT_Y, TT_HAS, TT_BG, TT_BX, TT_BY, TT_FLAG, PORT_TT_N };
#define PORT_TT_MAX 64
#define TT_TAIL 0xFFF1
/* 310 px: the widest original line ("Fruta deliciosa", 15 letters + 1 space) */
#define TT_MAXCOL 31
/* Counts the words of a title until its end mark. */
static int tt_words(const unsigned short *w, int max) {
    int n = 0;
    while (n < max && w[n] != 0xFFFF && w[n] != 0xFFFE) n++;
    return n;
}
/* letters + gap codes from a dialogue with a layout tail: returns the letter count (0 without a tail) */
static int tt_tail(const unsigned short *w, unsigned short *g, short *gap) {
    int n = tt_words(w, 256),
        t,
        k;
    for (t = 0; t < n && w[t] != TT_TAIL; t++) ;
    if (t >= n) return 0;
    int m = n - t;                                     /* marker + (letters - 1) codes */
    if (m > PORT_TT_MAX || m > t + 1) return 0;
    for (k = 0; k < m; k++) {
        g[k] = w[k] & 0xFFF;
        gap[k] = k ? (short)w[t + k] : 0;
    }
    return m;
}
/* places n letters (gap[k]: spaces before letter k, 0x100 = line break) on centred lines, wrapping at maxcol */
static void tt_place(int n, const short *gap, short *px, short *py, int maxcol) {
    int start[PORT_TT_MAX + 1], g2[PORT_TT_MAX], nl = 0, k;
    for (k = 0; k < n; k++) g2[k] = gap[k] & 0xFF;
    /* explicit lines, then greedy wrap of each at word starts */
    for (k = 0; k < n; ) {
        int e = k + 1;
        while (e < n && !(gap[e] & 0x100)) e++;
        int ls = k, w = 2, lastws = -1;
        start[nl++] = ls;
        for (int j = k + 1; j < e; j++) {
            int add = 2 + g2[j];
            if (g2[j]) lastws = j;
            if (w + add > maxcol) {
                int b = lastws > ls ? lastws : j;      /* break at the last word start, or inside a too-long word */
                start[nl++] = b;
                ls = b;
                lastws = -1;
                w = 2;
                for (int q = b + 1; q <= j; q++) {
                    w += 2 + g2[q];
                    if (g2[q]) lastws = q;
                }
                continue;
            }
            w += add;
        }
        k = e;
    }
    start[nl] = n;
    for (int li = 0; li < nl; li++) {
        int a = start[li],
            b = start[li + 1],
            w = 0;
        for (k = a; k < b; k++) w += 2 + (k > a ? g2[k] : 0);
        int col = -(w / 2),
            row = -2 * (nl - 1 - li);
        for (k = a; k < b; k++) {
            if (k > a) col += g2[k];
            px[k] = col * 10;
            py[k] = row * 14;
            col += 2;
        }
    }
}
#if PORT_VERSION_USA     /* the USA exe's banner tables (src/spawnEventTitle_scus94236.c) */
#define D_800804E0 D_800774F8
#define D_800804EC D_80077508
#endif
/* Works out how an event's title is split into lines and where they go. */
int port_title_layout(int completed, const signed char *p, const unsigned char *src, short *out) {
    extern unsigned short D_800804E0[];
    extern struct {
        unsigned short x, y;
    } D_800804EC[];
    extern int port_title_k;
    extern unsigned short port_title_e0[16];
    extern struct {
        unsigned short x, y;
    } port_title_ec[16];
    unsigned short tg[PORT_TT_MAX], bg[PORT_TT_MAX];
    short gap[PORT_TT_MAX], tx[PORT_TT_MAX], ty[PORT_TT_MAX], bx[PORT_TT_MAX], by[PORT_TT_MAX];
    int nt = 0, nb = 0, k;
    const unsigned short *w = (const unsigned short *)src;
    int ff = 0, bt = 0;
    if ((nt = tt_tail(w, tg, gap)) > 0) ff = 1, tt_place(nt, gap, tx, ty, TT_MAXCOL);
    else if (p) {
        for (k = 0; p[4 * k] != -1 && k < PORT_TT_MAX; k++) {
            if (p[4 * k + 2] >= 40) continue;          /* a hidden record (title shorter than its list): no letter */
            tg[nt] = w[k] & 0xFFF;
            tx[nt] = p[4 * k + 1] * 10;
            ty[nt] = p[4 * k + 2] * 14;
            nt++;
        }
    } else {
        nt = tt_words(w, PORT_TT_MAX);
        for (k = 0; k < nt; k++) {
            tg[k] = w[k] & 0xFFF;
            gap[k] = 0;
        }
        tt_place(nt, gap, tx, ty, TT_MAXCOL);
    }
    if (completed == 1) {
        unsigned char *base = *(unsigned char **)((unsigned char *)port_scratch + 0x39C);
        const unsigned short *d0 = 0;
        if (base) {
            unsigned char *off = base + *(unsigned short *)(base + 8);
            d0 = (const unsigned short *)(off + *(unsigned short *)off);
        }
        if (d0 && (nb = tt_tail(d0, bg, gap)) > 0) {
            bt = 1;
            for (k = 1; k < nb; k++) gap[k] &= 0xFF;   /* one line: a break is a space */
            tt_place(nb, gap, bx, by, TT_MAXCOL);
        } else {
            int K = port_title_k ? port_title_k : 6;
            for (k = 0; k < K && nb < PORT_TT_MAX; k++) {
                unsigned short gid = port_title_k ? port_title_e0[k] : D_800804E0[k];
                short x = (short)(port_title_k ? port_title_ec[k].x : D_800804EC[k].x),
                      y = (short)(port_title_k ? port_title_ec[k].y : D_800804EC[k].y);
                if (y == 400) continue;                /* a letter the banner does not show (shorter text) */
                bg[nb] = gid;
                bx[nb] = x;
                by[nb] = 0;
                nb++;
            }
            if (nb) {                                  /* centred on x 0 */
                int lo = bx[0],
                    hi = bx[0];
                for (k = 1; k < nb; k++) {
                    if (bx[k] < lo) lo = bx[k];
                    if (bx[k] > hi) hi = bx[k];
                }
                int sh = (lo + hi) / 2;
                for (k = 0; k < nb; k++) bx[k] -= sh;
            }
        }
    }
    int n = nt > nb ? nt : nb;
    if (n > PORT_TT_MAX) n = PORT_TT_MAX;
    for (k = 0; k < n; k++) {
        short *o = out + k * PORT_TT_N;
        o[TT_HAS] = k < nt;
        o[TT_G] = k < nt ? tg[k] : 0;
        o[TT_X] = k < nt ? tx[k] : 0;
        o[TT_Y] = k < nt ? ty[k] : 0;
        o[TT_BG] = k < nb ? bg[k] : nb ? bg[0] : tg[0];
        o[TT_BX] = k < nb ? bx[k] : 0;
        o[TT_BY] = k < nb ? by[k] : 0;
        o[TT_FLAG] = k < nb ? 0x80 | (k & 0x7F) : 2;  /* bit 7: becomes a banner letter (l8Type01MoveStep step 6) */
        /* bit 14: a port layout (free-form title or banner text); the USA mover keeps the letter flying until it
           reaches its banner slot (src/func_8002DEC4_scus94236.c case 8) */
        if (k < nb && (ff || bt)) o[TT_FLAG] |= 0x4000;
    }
    if (port_verbose)
        port_printf("[port] event title: %d letters%s, banner %d letters%s, %d tiles\n", nt, ff ? " (free-form)" : "",
                    nb, completed == 1 ? "" : " (not completed)", n);
    return n;
}
/* Shows the test titles when their frame comes. */
void port_title_tick(void) {
    if (!title_due) return;
    title_due = 0;
    if (title_start == 2) {
        extern void spawnEventTitle(int, int, int, int);
        /* as setEventComplete does: the title, then the "completed" banner */
        spawnEventTitle(title_id, 1, 1, 0);
        port_printf("[port] frame %d: event title 0x%02X spawned completed\n", port_frame, title_id);
    } else if (title_start) {
        extern unsigned char SCRIPT_FLAGS[];
        extern unsigned char setEventStarted(int, int, int);
        SCRIPT_FLAGS[title_id] = 0;
        setEventStarted(title_id, 0, 0);
        port_printf("[port] frame %d: event 0x%02X started (setEventStarted)\n", port_frame, title_id);
    } else {
        extern void spawnEventTitle(int, int, int, int);
        spawnEventTitle(title_id, 0, 120, 0);
        port_printf("[port] frame %d: event title 0x%02X spawned\n", port_frame, title_id);
    }
}
/* --movie FRAME:ID (debug): play movie ID at that vblank as updateA00ScrollController's case 11 does (movie mode,
   the player task), so a mid-game FMV can be timed headless */
void port_movie_add(const char *s) {
    int f = 0;
    while (*s >= '0' && *s <= '9') f = f * 10 + *s++ - '0';
    if (*s++ != ':') return;
    movie_frame = f;
    movie_id = 0;
    while (*s >= '0' && *s <= '9') movie_id = movie_id * 10 + *s++ - '0';
}
/* --test-item FRAME:ID[:B] (debug): the item popup printInfoMessage(ID, B) (B = 0 obtained by default) at that
   vblank */
static int item_frame, item_id, item_b;
/* Test aid: adds an item to give at a frame. */
void port_test_item_add(const char *s) {
    int f = 0;
    while (*s >= '0' && *s <= '9') f = f * 10 + *s++ - '0';
    if (*s++ != ':') return;
    item_frame = f;
    item_id = 0;
    item_b = 0;
    while (*s >= '0' && *s <= '9') item_id = item_id * 10 + *s++ - '0';
    if (*s++ == ':') while (*s >= '0' && *s <= '9') item_b = item_b * 10 + *s++ - '0';
}
/* --test-message FRAME:K:L (debug): the message box showMessageBox(K, L) at that vblank (screenshots of the
   button prompts, docs/PORT.md "Button prompts") */
static int msg_frame, msg_k, msg_l;
/* Test aid: adds a message to show at a frame. */
void port_test_message_add(const char *s) {
    int f = 0;
    while (*s >= '0' && *s <= '9') f = f * 10 + *s++ - '0';
    if (*s++ != ':') return;
    msg_frame = f;
    msg_k = 0;
    msg_l = 0;
    while (*s >= '0' && *s <= '9') msg_k = msg_k * 10 + *s++ - '0';
    if (*s++ == ':') while (*s >= '0' && *s <= '9') msg_l = msg_l * 10 + *s++ - '0';
}
/* Forgets the values to write to memory. */
void port_poke_reset(void) {
    n_pokes = 0;
    dump_ram_path = 0;
    menu_frame = 0;
    title_frame = 0;
    movie_frame = 0;
    item_frame = 0;
    msg_frame = 0;
}
/* Work of the port on every frame. */
void port_vblank(void) {
    /* (--frameskip test: every other frame) */
    {
        extern int port_frameskip, port_skip_draw;
        if (port_frameskip == 2) port_skip_draw = port_frame & 1;
        /* the turbo action (shims/pad.c): two frames in three are not drawn nor shown (gpu.c's --frameskip path), so the
           display's vsync does not hold the game back to its refresh rate */
        extern int port_turbo;
        static int saved = -1, n;
        if (port_turbo) {
            if (saved < 0) {
                saved = port_frameskip;
                port_frameskip = 3;
            }
            port_skip_draw = (++n % 3) != 0;
        } else if (saved >= 0) {
            port_frameskip = saved;
            saved = -1;
            port_skip_draw = 0;
        }
    }
    if (port_stall_frame && port_frame + 1 == port_stall_frame) port_sleep_us((unsigned long long)port_stall_ms * 1000);
    if (port_realtime) {
        /* absolute schedule from one epoch (no relative sleeps: their rounding would accumulate into a faster or
           slower game).  Late by more than one period (a slow frame, the viewer pipe blocked): the schedule is
           re-anchored to now, so at most one vblank runs without waiting and the game drops to real time instead of
           running a burst of fast frames to catch up. */
        /* the turbo action (shims/pad.c, R2 by default): paced at 3x while held; the schedule starts again from now
           on each change */
        extern int port_turbo;
        static int turbo_was;
        unsigned hz = (unsigned)port_hz * (port_turbo ? 3u : 1u);
        if (port_turbo != turbo_was) {
            turbo_was = port_turbo;
            vblank_epoch_us = 0;
        }
        unsigned long long now = port_time_us(),
                           period = 1000000ull / hz;
        if (!vblank_epoch_us) {
            vblank_epoch_us = now;
            vblank_n = 0;
        }
        vblank_n++;
        unsigned long long due = vblank_epoch_us + (unsigned long long)vblank_n * 1000000ull / hz;
        {   /* --frameskip: behind the clock, the next frame is not drawn (three in a row at most); then the
               schedule is only given up when four periods late, or the frames skipped would win nothing back */
            extern int port_frameskip, port_skip_draw;
            static int run;
            if (port_frameskip == 1) {
                if (now > due + period / 8 && run < 3) {
                    port_skip_draw = 1;
                    run++;
                } else {
                    port_skip_draw = 0;
                    run = 0;
                }
            }
            if (port_frameskip == 1 && now <= due + 4 * period) {
                if (due > now) {
                    port_sleep_until_us(due);
                    port_prof_wait_us += port_time_us() - now;
                }
                goto paced;
            }
        }
        if (now > due + period) {
            vblank_epoch_us = now - (unsigned long long)vblank_n * 1000000ull / hz;
            due = now;
            if (port_hfr_fps && !port_turbo) {   /* (turbo: no interpolated presents, gpu.c) */
                extern void port_hfr_wait(unsigned long long, unsigned long long, int);
                port_hfr_wait(due, period, 1);
            }
        }
        else if (port_hfr_fps && !port_turbo) {
            extern void port_hfr_wait(unsigned long long, unsigned long long, int);
            port_hfr_wait(due, period, 1);
            port_prof_wait_us += port_time_us() - now;
        } else if (due > now) {
            port_sleep_until_us(due);
            port_prof_wait_us += port_time_us() - now;
        }
    paced:
        {
            unsigned long long t = port_time_us();
            if (!vb_total_t0) vb_total_t0 = t;
            vb_total_n++;
            if (vb_last_us) {
                unsigned long long d = t - vb_last_us;
                vb_hist[vb_bucket(d)]++;
                if (d > vb_max_us) vb_max_us = d;
            }
            vb_last_us = t;
        }
        if (port_show_fps) {
            static unsigned long long t0;
            static int n0;
            unsigned long long t = port_time_us();
            if (!t0) {
                t0 = t;
                n0 = port_frame;
            } else if (t - t0 >= 1000000ull) {
                extern int port_sound_samples_last_second(void);
                int audio_rate = port_sound_samples_last_second();
                /* ms per frame: game = everything that is not one of the three timed parts (the game's own code,
                   the shims, the fault emulation); draw = DrawOTag (gpu.c); present = the frame readout + SDL
                   upload/present (blocks on the display's vsync when the driver honours PRESENTVSYNC); wait = the
                   pacing sleep.  lowmem = emulated null-page accesses this second (lowmem.c), top 3 sites when > 0. */
                int n_frames = port_frame - n0;
                if (n_frames < 1) n_frames = 1;
                unsigned long long elapsed_us = t - t0,
                                   other = port_prof_draw_us + port_prof_wait_us + port_prof_present_us;
                unsigned long long game = elapsed_us > other ? elapsed_us - other : 0;
                char low[256];
                port_low_second(low, sizeof low);
                if (port_hfr_fps) {   /* --fps: the presents of this second, and how many of them were interpolated */
                    extern void port_hfr_second(char *, int);
                    size_t n = strlen(low);
                    port_hfr_second(low + n, (int)(sizeof low - n));
                }
                /* (the present's part of the panel, --second-screen, and the sound mixer, inside game, are also given
                   on their own) */
                game = game > port_prof_sound_us ? game - port_prof_sound_us : 0;
                {   /* (the room: AREA / section, which a log of a slow stretch needs to say where it was) */
                    const unsigned char *g = port_ram_ptr(PORT_A_GAME);
                    size_t len = strlen(low);
                    snprintf(low + len, sizeof low - len, " room %u:%u", *(const unsigned short *)g,
                             *(const unsigned short *)(g + 2));
                }
                port_printf("[port] fps: %d.%02d vblank/s (frame %d, %d audio samples/s) ms/frame: game %llu.%llu "
                            "draw %llu.%llu present %llu.%llu (panel %llu.%llu) sound %llu.%llu wait %llu.%llu;%s\n",
                            (int)(n_frames * 100000000ull / elapsed_us / 100),
                            (int)(n_frames * 100000000ull / elapsed_us % 100), port_frame, audio_rate,
                            game / n_frames / 1000, game / n_frames / 100 % 10, port_prof_draw_us / n_frames / 1000,
                            port_prof_draw_us / n_frames / 100 % 10, port_prof_present_us / n_frames / 1000,
                            port_prof_present_us / n_frames / 100 % 10, port_prof_panel_us / n_frames / 1000,
                            port_prof_panel_us / n_frames / 100 % 10, port_prof_sound_us / n_frames / 1000,
                            port_prof_sound_us / n_frames / 100 % 10, port_prof_wait_us / n_frames / 1000,
                            port_prof_wait_us / n_frames / 100 % 10, low);
                port_prof_draw_us = port_prof_wait_us = port_prof_present_us = port_prof_panel_us
                    = port_prof_sound_us = 0;
                if (port_show_fps >= 2) vb_hist_print("this second");
                t0 = t;
                n0 = port_frame;
            }
        }
    }
    else if (port_hfr_fps) {
        extern void port_hfr_wait(unsigned long long, unsigned long long, int);
        port_hfr_wait(0, 1000000ull / (unsigned)port_hz, 0);
    }
    port_frame++;
    if (port_in_game && game_start_frame < 0) game_start_frame = port_frame;
    for (int i = 0; i < n_pokes; i++)
        /* due now: in-game pokes count from the game's start, a negative frame repeats every -frame vblanks */
        if (pokes[i].ingame ? game_start_frame >= 0 && port_frame == game_start_frame + pokes[i].frame
                            : pokes[i].frame == port_frame
                                  || (pokes[i].frame < 0 && port_frame % -pokes[i].frame == 0)) {
            u32 a = pokes[i].addr,
                v = pokes[i].value;
            for (int k = 0; k < pokes[i].count; k++, a += pokes[i].size)   /* SIZExCOUNT: consecutive values */
            {
                void *p = port_ram_ptr(a);
                if (!p) continue;
                if (pokes[i].size == 4) *(u32 *)p = v;
                else if (pokes[i].size == 2) *(u16 *)p = v;
                else *(u8 *)p = v;
            }
        }
    /* runtime/fuzzy_mods.c: the FuzzynessUK mods' per-vblank work (Fast Tomba, Warp Anywhere ...) */
    {
        extern void port_fuzzy_vblank(void);
        port_fuzzy_vblank();
    }
    /* --sweep-x (runtime/ws_poplog.c) */
    {
        extern void port_sweep_vblank(void);
        port_sweep_vblank();
    }
    /* the widescreen tables of the last room go (runtime/ws_heap.c) */
    {
        extern void port_ws_heap_vblank(void);
        port_ws_heap_vblank();
    }
    port_trace("vblank", port_frame);
    {
        extern void port_ovl_snapshot(void);
        port_ovl_snapshot();
    }
    if (dump_ram_path && port_frame == dump_ram_frame) dump_ram();
    if (menu_frame && port_frame == menu_frame) menu_open();
    if (item_frame && port_frame == item_frame) {
        extern void *printInfoMessage(int, int);
        printInfoMessage(item_id, item_b);
        port_printf("[port] frame %d: item popup %d/%d\n", port_frame, item_id, item_b);
    }
    if (title_frame && port_frame == title_frame) title_due = 1;
    if (msg_frame && port_frame == msg_frame) {
        extern void *showMessageBox(short, short, int, int);
        showMessageBox(msg_k, msg_l, 0xa0, 0x8c);
        port_printf("[port] frame %d: message box %d/%d\n", port_frame, msg_k, msg_l);
    }
    if (movie_frame && port_frame == movie_frame) {
        extern void ThreadCreate(int, void *), SoundStopAll(void), moviePlayerTask(void);
        SPAD8(0x1C6) = 2;
        SoundStopAll();
        SPAD8(0x1CC) = 1;
        SPAD8(0x1CD) = (unsigned char)movie_id;
        ThreadCreate(1, (void *)moviePlayerTask);
        port_printf("[port] frame %d: movie %d started (--movie)\n", port_frame, movie_id);
    }
    port_rewind_vblank();   /* (runtime/rewind.c: the rewind action, before the pad and the game's handler) */
    port_pad_vblank();
    {
        extern void port_st_vblank(void);
        port_st_vblank();
    }
    if (port_vsync_event_fn) call_psx(port_vsync_event_fn);
    if (vsync_cb) call_psx((void *)vsync_cb);
    /* sound first: with both pipes on, a player that interleaves audio and video by timestamp finds the
       audio of this vblank already buffered while it reads the (larger) video frame */
    {
        unsigned long long t0 = port_time_us();
        port_sound_vblank();
        port_prof_sound_us += port_time_us() - t0;
    }
    {
        unsigned long long t0 = port_time_us();
        port_gpu_vblank();
        port_prof_present_us += port_time_us() - t0;
    }
    {   /* -v: report area / section changes and (every 50 frames) where the player is */
        static int last = -1;
        int area_sec = *(u16 *)PORT_M0(PORT_A_GAME) << 16 | *(u16 *)PORT_M0(PORT_A_GAME + 2);
        u8 *hp = *(u8 **)(PORT_M0(PORT_A_PLAYER) + 0x40);
        int px = port_is_ram_ptr(hp) ? *(s16 *)(hp + 2) : -1;
        int py = *(s16 *)(PORT_M0(PORT_A_PLAYER) + 0x16);
        if (port_verbose && (area_sec != last || port_verbose >= 3 || port_frame % (port_verbose >= 2 ? 10 : 50) == 0))
            port_printf("[port] frame %d: area %d section %d, player at %d,%d%s", port_frame, area_sec >> 16,
                        area_sec & 0xFFFF, px, py, area_sec != last ? " (changed)" : "");
        if (port_verbose >= 3) {   /* -v -v -v: mode.step.state, air state (ac), velY, and the held/bitten object */
            extern unsigned char GRABBED_OBJECT[];   /* (each release's own address) */
            u8 *player_obj = PORT_M0(PORT_A_PLAYER);
            u8 *held = *(u8 **)(player_obj + 0xE4);
            port_printf(" %d.%d.%d ac=%d vy=%d g=%x 9e=%d", player_obj[4], player_obj[5], player_obj[6],
                        player_obj[0xAC], *(s16 *)(player_obj + 0x7E),
                        port_is_ram_ptr(*(u8 **)GRABBED_OBJECT)
                            ? 0x80000000u + (u32)(*(u8 **)GRABBED_OBJECT - (u8 *)port_ram)
                            : *(u32 *)GRABBED_OBJECT,
                        player_obj[0x9E]);
            if (player_obj[0xAC] == 2 && port_is_ram_ptr(held)) {
                u8 *held_pos = *(u8 **)(held + 0x40);
                port_printf(" held=%02x@%d,%d", *(u8 *)(held + 2),
                            port_is_ram_ptr(held_pos) ? *(s16 *)(held_pos + 2) : -1, *(s16 *)(held + 0x16));
            }
        }
        /* ... and the active category-2 type-2 objects (AREA00: koma pigs): x,y mode.step.state ac */
        if (port_verbose >= 3) {
            /* the layer list (initLayer1DrawList): entries grow downwards from the base */
            u8 *layer_list = PORT_M0(PORT_A_OBJECT_POOL);   /* (0x800A6610 on PAL) */
            for (int i = 1; i < 64; i++) {
                u8 *b = *(u8 **)(layer_list - 4 * i);
                if (!port_is_ram_ptr(b)) break;
                u8 *pig_pos = *(u8 **)(b + 0x40);
                if ((b[0] & 1) && b[2] == 2)
                    port_printf(" pig@%d,%d %d.%d.%d ac=%d", port_is_ram_ptr(pig_pos) ? *(s16 *)(pig_pos + 2) : -1,
                                *(s16 *)(b + 0x16), b[4], b[5], b[6], b[0xAC]);
            }
        }
        if (port_verbose && (area_sec != last || port_verbose >= 3 || port_frame % (port_verbose >= 2 ? 10 : 50) == 0))
            port_printf("\n");
        last = area_sec;
    }
    if (port_frame % 100 == 0) {
        extern int port_cd_stats(int *);
        extern int port_gpu_lists(void), port_gpu_packets(void);
        int n_sectors,
            reads = port_cd_stats(&n_sectors);
        port_printf("[port] frame %d: %d CD reads (%d sectors), %d ordering tables drawn (%d packets); tasks:",
                    port_frame, reads, n_sectors, port_gpu_lists(), port_gpu_packets());
        for (int i = 0; i < 3; i++) {
            u8 *t = (u8 *)port_hiram + i * 0x70;
            void *entry = *(void **)(t + 0xC);
            unsigned long off = 1;
            const char *sym_name = entry ? port_sym_near(entry, &off) : "-";
            port_printf(" [%d st=%d %s step=%d.%d]", i, *(s16 *)t, off ? "-" : sym_name, *(u16 *)(t + 0x48),
                        *(u16 *)(t + 0x4A));
        }
        port_printf(" gameState=%02x, overlay %s\n", SPAD8(0x1CC), port_resident_overlay());
    }
    if (port_max_frames && port_frame >= port_max_frames) {
        port_printf("[port] reached %d frames, stopping\n", port_frame);
        port_stub_report();
        port_pacing_report();
        {
            extern void port_low_report(void);
            port_low_report();
        }
        {
            extern void port_audio_close(void);
            port_audio_close();
        }
        port_quit(0);
    }
}

/* BIOS call: turns the interrupts off. Not needed here. */
int EnterCriticalSection(void) { return 1; }
/* BIOS call: turns the interrupts on. Not needed here. */
void ExitCriticalSection(void) {}
/* OpenEvent/CloseEvent/TestEvent/DeliverEvent: shims/card.c (the memory card is the only event source) */
int EnableEvent(int ev) { return 1; }
/* BIOS call: turns an event off. */
int DisableEvent(int ev) { return 1; }
/* BIOS call: waits for an event. Here it never has to wait. */
int WaitEvent(int ev) { return 1; }
/* BIOS call: makes a task. */
int OpenTh(void *fn, u32 sp, u32 gp) { return port_thread_open(fn); }
/* BIOS call: changes to another task. */
int ChangeTh(int h) {
    port_thread_change(h);
    return 1;
}
/* BIOS call: ends a task. */
int CloseTh(int h) {
    port_thread_close(h);
    return 1;
}
/* BIOS call: clears the instruction cache. Not needed here. */
void FlushCache(void) {}
/* Value of the gp register. Not used here. */
u32 GetGp(void) { return 0; }
/* BIOS call: adds an interrupt handler. Not used here. */
void SysEnqIntRP(int p, void *q) {}
/* BIOS call: removes an interrupt handler. Not used here. */
void SysDeqIntRP(int p, void *q) {}
/* BIOS call: how the timers clear their interrupt. Not used here. */
int ChangeClearRCnt(int t, int m) { return 0; }
/* BIOS call: how the controllers clear their interrupt. Not used here. */
int ChangeClearPAD(int v) { return 0; }
int SetVideoMode(int m) { return 1; /* PAL */ }
/* BIOS call: sets the memory for malloc. Not used here. */
void InitHeap(void *p, u32 n) {}
/* Psy-Q libetc: sets up the interrupts. Not needed here. */
int ResetCallback(void) { return 0; }
/* Psy-Q libetc: stops the interrupts. Not needed here. */
int StopCallback(void) { return 0; }
/* Psy-Q libetc: starts the interrupts again. Not needed here. */
int RestartCallback(void) { return 0; }
/* Psy-Q libetc: sets the function to call on every frame. */
int VSyncCallback(void (*f)(void)) {
    if (f && port_verbose) port_printf("[port] VSyncCallback(%p) registered\n", (void *)f);
    vsync_cb = f;
    return 0;
}
/* Psy-Q libetc: sets one of the functions to call on every frame. */
int VSyncCallbacks(int n, void (*f)(void)) {
    if (n == 0) vsync_cb = f;
    return 0;
}
/* Psy-Q libetc: function to call when a transfer ends. Not used here. */
int DMACallback(int ch, void *f) { return 0; }
/* Psy-Q libetc: function to call on an interrupt. Not used here. */
int InterruptCallback(int n, void *f) { return 0; }
/* Psy-Q libcd: lets go of the CD. Not needed here. */
int CdRemove(void) { return 0; }
/* Psy-Q libpad: internal. Not needed here. */
int _padChkVsync(void) { return 0; }
/* Function of the original game that is not needed here. */
void FUN_8006bac4(void) {}
/* BIOS call: lets go of the CD. Not needed here. */
void _96_remove(void) {}
/* BIOS call: starts the CD file system (not needed here). */
void _96_init(void) {}
void __main(void) {}   /* crt0 constructor hook: nothing to run */

/* Psy-Q libetc: waits for the next frame, or tells how many have passed. */
int VSync(int mode) {
    static int last;
    port_trace("VSync", mode);
    if (mode < 0) return port_frame;
    if (mode == 1) {
        int r = port_frame - last;
        return r;
    }
    int n = mode == 0 ? 1 : mode;
    port_vblank_nested++;   /* (not the main loop's pacing wait: runtime/rewind.c) */
    for (int i = 0; i < n; i++) port_vblank();
    port_vblank_nested--;
    int r = port_frame - last;
    last = port_frame;
    return r;
}

/* memory card: shims/card.c */

/* ================================================================== libgpu: see gpu.c */

/* ================================================================== libgte */
void port_gte_ctc2(int r, unsigned long v);
unsigned long port_gte_cfc2(int r);
void port_gte_mtc2(int r, unsigned long v);
unsigned long port_gte_mfc2(int r);
void port_gte_op(unsigned long op);
#define PK(a, b) (((u32)(u16)(a)) | ((u32)(u16)(b) << 16))
/* Loads a matrix into the geometry engine. */
static void load_matrix(int base, MATRIX *m) {
    port_gte_ctc2(base, PK(m->m[0][0], m->m[0][1]));
    port_gte_ctc2(base + 1, PK(m->m[0][2], m->m[1][0]));
    port_gte_ctc2(base + 2, PK(m->m[1][1], m->m[1][2]));
    port_gte_ctc2(base + 3, PK(m->m[2][0], m->m[2][1]));
    port_gte_ctc2(base + 4, (u16)m->m[2][2]);
}
/* Psy-Q libgte: sets up the geometry engine. */
void InitGeom(void) {
    port_gte_ctc2(29, 0x155);
    port_gte_ctc2(30, 0x100);
    port_gte_ctc2(26, 1000);
    port_gte_ctc2(27, -0x1062);
    port_gte_ctc2(28, 0x1400000);
}
/* Psy-Q libgte: sets the distance to the screen. */
void SetGeomScreen(int h) { port_gte_ctc2(26, h); }
/* Psy-Q libgte: sets the centre of the picture. */
void SetGeomOffset(int x, int y) {
    port_gte_ctc2(24, x << 16);
    port_gte_ctc2(25, y << 16);
}
/* Psy-Q libgte: sets the rotation matrix. */
void SetRotMatrix(MATRIX *m) { load_matrix(0, m); }
/* Psy-Q libgte: sets the light matrix. */
void SetLightMatrix(MATRIX *m) { load_matrix(8, m); }
/* Psy-Q libgte: sets the light colour matrix. */
void SetColorMatrix(MATRIX *m) { load_matrix(16, m); }
/* Psy-Q libgte: sets the translation. */
void SetTransMatrix(MATRIX *m) {
    port_gte_ctc2(5, m->t[0]);
    port_gte_ctc2(6, m->t[1]);
    port_gte_ctc2(7, m->t[2]);
}
/* Psy-Q libgte: sets the ambient colour. */
void SetBackColor(int r, int g, int b) {
    port_gte_ctc2(13, r << 4);
    port_gte_ctc2(14, g << 4);
    port_gte_ctc2(15, b << 4);
}
/* Psy-Q libgte: sets the colour of the fog. */
void SetFarColor(int r, int g, int b) {
    port_gte_ctc2(21, r << 4);
    port_gte_ctc2(22, g << 4);
    port_gte_ctc2(23, b << 4);
}

/* rsin/rcos: 4096 = 1.0 over a 4096-step circle; table built once with a Taylor series (no libm) */
static s16 sintab[1025];
/* Builds the sine table the first time. */
static void sin_init(void) {
    if (sintab[1024]) return;
    for (int i = 0; i <= 1024; i++) {
        double x = i * (3.14159265358979323846 / 2048.0),
               t = x,
               s = x;
        for (int k = 1; k < 12; k++) {
            t *= -x * x / ((2 * k) * (2 * k + 1));
            s += t;
        }
        sintab[i] = (s16)(s * 4096.0 + 0.5);
    }
}
/* Psy-Q libgte: sine (4096 = a full turn). */
int rsin(int a) {
    sin_init();
    a &= 4095;
    if (a < 1024) return sintab[a];
    if (a < 2048) return sintab[2048 - a];
    if (a < 3072) return -sintab[a - 2048];
    return -sintab[4096 - a];
}
/* Psy-Q libgte: cosine (4096 = a full turn). */
int rcos(int a) { return rsin(a + 1024); }
/* Psy-Q libgte: angle of a vector. */
int ratan2(int y, int x) {
    /* binary search on the angle: monotone in the first octant */
    int neg_y = y < 0,
        neg_x = x < 0,
        swap;
    unsigned ay = neg_y ? -y : y,
             ax = neg_x ? -x : x;
    if (!ax && !ay) return 0;
    swap = ay > ax;
    /* ratio <= 1 */
    unsigned num = swap ? ax : ay,
             den = swap ? ay : ax;
    int lo = 0, hi = 512;                                        /* 0..45 degrees */
    while (lo < hi) {
        int m = (lo + hi + 1) / 2;
        if ((long long)rsin(m) * den <= (long long)rcos(m) * num) lo = m;
        else hi = m - 1;
    }
    int a = swap ? 1024 - lo : lo;
    if (neg_x) a = 2048 - a;
    if (neg_y) a = -a;
    return a;
}
/* Square root of a whole number. */
static u32 isqrt(u32 v) {
    u32 r = 0,
        b = 1u << 30;
    while (b > v) b >>= 2;
    while (b) {
        if (v >= r + b) {
            v -= r + b;
            r = (r >> 1) + b;
        } else r >>= 1;
        b >>= 2;
    }
    return r;
}
/* Psy-Q libgte: square root. */
int SquareRoot0(int v) { return isqrt((u32)v); }
int csqrt(int v) { return (int)isqrt((u32)v << 12 >> 0) ; }  /* fixed 20.12 */

/* Psy-Q libgte: turns a matrix around the X axis. */
MATRIX *RotMatrixX(int r, MATRIX *m) {
    int s = rsin(r),
        c = rcos(r);
    for (int i = 0; i < 3; i++) {
        int a = m->m[1][i],
            b = m->m[2][i];
        m->m[1][i] = (c * a - s * b) >> 12;
        m->m[2][i] = (s * a + c * b) >> 12;
    }
    return m;
}
/* Psy-Q libgte: turns a matrix around the Y axis. */
MATRIX *RotMatrixY(int r, MATRIX *m) {
    int s = rsin(r),
        c = rcos(r);
    for (int i = 0; i < 3; i++) {
        int a = m->m[0][i],
            b = m->m[2][i];
        m->m[0][i] = (c * a + s * b) >> 12;
        m->m[2][i] = (-s * a + c * b) >> 12;
    }
    return m;
}
/* Psy-Q libgte: turns a matrix around the Z axis. */
MATRIX *RotMatrixZ(int r, MATRIX *m) {
    int s = rsin(r),
        c = rcos(r);
    for (int i = 0; i < 3; i++) {
        int a = m->m[0][i],
            b = m->m[1][i];
        m->m[0][i] = (c * a - s * b) >> 12;
        m->m[1][i] = (s * a + c * b) >> 12;
    }
    return m;
}
/* Psy-Q libgte: makes a rotation matrix from three angles. */
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m) {
    /* Psy-Q RotMatrix: M = Rx * Ry * Rz applied as rotate Z, then Y, then X */
    int sx = rsin(r->vx),
        cx = rcos(r->vx),
        sy = rsin(r->vy),
        cy = rcos(r->vy),
        sz = rsin(r->vz),
        cz = rcos(r->vz);
    m->m[0][0] = (cy * cz) >> 12;
    m->m[0][1] = -(cy * sz) >> 12;
    m->m[0][2] = sy;
    m->m[1][0] = ((cx * sz) >> 12) + (((sx * sy) >> 12) * cz >> 12);
    m->m[1][1] = ((cx * cz) >> 12) - (((sx * sy) >> 12) * sz >> 12);
    m->m[1][2] = -(sx * cy) >> 12;
    m->m[2][0] = ((sx * sz) >> 12) - (((cx * sy) >> 12) * cz >> 12);
    m->m[2][1] = ((sx * cz) >> 12) + (((cx * sy) >> 12) * sz >> 12);
    m->m[2][2] = (cx * cy) >> 12;
    return m;
}
/* libgte MulMatrix0 (MAIN0 0x8006395C) runs on the GTE: it loads a into the rotation matrix (RT) and leaves it
   there, then MVMVAs each column of b (results read back from IR1-3).  Callers rely on that side effect:
   drawObjectModelCameraFixed (the event-title letters) does MulMatrix0(&base, &rot, &M) and then
   ApplyRotMatrix(pos) before SetRotMatrix(&M), so the position is rotated by the base matrix; a pure-C product
   left the previous letter's tilted matrix in RT and every letter but the first drawn swung around */
MATRIX *MulMatrix0(MATRIX *a, MATRIX *b, MATRIX *c) {
    s16 t[3][3];
    load_matrix(0, a);
    for (int j = 0; j < 3; j++) {
        port_gte_mtc2(0, PK(b->m[0][j], b->m[1][j]));
        port_gte_mtc2(1, (u16)b->m[2][j]);
        port_gte_op(0x00486012);   /* MVMVA sf=1 mx=RT v=V0 cv=none */
        for (int i = 0; i < 3; i++) t[i][j] = (s16)port_gte_mfc2(9 + i);
    }
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) c->m[i][j] = t[i][j];
    return c;
}
/* libgte ScaleMatrix (MAIN0 0x80063CAC, called as FUN_80063cac by drawObjectModelRotScaled): column j of the
   rotation part scaled by v[j]; the R3000 code does multu on the sign-extended element and the whole 32-bit
   scale, keeps the low word and shifts it by 12, so the product wraps at 32 bits */
MATRIX *ScaleMatrix(MATRIX *m, VECTOR *v) {
    s32 sc[3] = { v->vx, v->vy, v->vz };
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++)
        m->m[i][j] = (s16)((s32)((u32)m->m[i][j] * (u32)sc[j]) >> 12);
    return m;
}
/* libgte ApplyMatrix/ApplyMatrixSV/ApplyMatrixLV load m into the GTE rotation matrix like MulMatrix0 (the
   retail code starts with ctc2 0-4) and leave it there: keep that side effect */
VECTOR *ApplyMatrix(MATRIX *m, SVECTOR *v, VECTOR *r) {
    load_matrix(0, m);
    s32 x = v->vx,
        y = v->vy,
        z = v->vz;
    r->vx = (m->m[0][0] * x + m->m[0][1] * y + m->m[0][2] * z) >> 12;
    r->vy = (m->m[1][0] * x + m->m[1][1] * y + m->m[1][2] * z) >> 12;
    r->vz = (m->m[2][0] * x + m->m[2][1] * y + m->m[2][2] * z) >> 12;
    return r;
}
/* Psy-Q libgte: multiplies a matrix by a vector, with a 16-bit result. */
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v, SVECTOR *r) {
    VECTOR t;
    ApplyMatrix(m, v, &t);
    r->vx = t.vx;
    r->vy = t.vy;
    r->vz = t.vz;
    return r;
}
/* Psy-Q libgte: multiplies a matrix by a 32-bit vector. */
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v, VECTOR *r) {
    load_matrix(0, m);
    long long x = v->vx,
              y = v->vy,
              z = v->vz;
    r->vx = (s32)((m->m[0][0] * x + m->m[0][1] * y + m->m[0][2] * z) >> 12);
    r->vy = (s32)((m->m[1][0] * x + m->m[1][1] * y + m->m[1][2] * z) >> 12);
    r->vz = (s32)((m->m[2][0] * x + m->m[2][1] * y + m->m[2][2] * z) >> 12);
    return r;
}
/* Psy-Q libgte: turns a vector with the current rotation matrix. */
VECTOR *ApplyRotMatrix(SVECTOR *v, VECTOR *r) {
    port_gte_mtc2(0, PK(v->vx, v->vy));
    port_gte_mtc2(1, (u16)v->vz);
    port_gte_op(0x00486012);   /* MVMVA sf=1 mx=RT v=V0 cv=none */
    r->vx = (s32)port_gte_mfc2(25);
    r->vy = (s32)port_gte_mfc2(26);
    r->vz = (s32)port_gte_mfc2(27);
    return r;
}
/* Psy-Q libgte: projects a point to the screen. */
int RotTransPers(SVECTOR *v, s32 *sxy, s32 *p, s32 *flag) {
    port_gte_mtc2(0, PK(v->vx, v->vy));
    port_gte_mtc2(1, (u16)v->vz);
    port_gte_op(0x00180001);
    *sxy = (s32)port_gte_mfc2(14);
    *p = (s32)port_gte_mfc2(8);
    *flag = (s32)port_gte_cfc2(31);
    return (s32)port_gte_mfc2(19) >> 2;
}

/* ================================================================== libcd (reads the user's disc image) */
static FILE *cd_fp;
static int cd_raw;
/* Reads at a place of a file. */
static int port_pread(FILE *f, void *buf, int n, long long off) {
    if (fseeko(f, off, SEEK_SET)) return -1;
    return (int)fread(buf, 1, n, f);
}
/* Error number of the last file call. */
static int port_last_error(void) { return errno; }
static int cd_pos;                     /* next LBA */
static void *cd_ready_cb, *cd_sync_cb, *cd_read_cb;
static u8 cd_mode = 0x80;
/* CdlSetfilter: the XA file / channel played when cd_mode has CdlModeSF */
static u8 cd_filter_file, cd_filter_chan;
/* A `.cue` names the data track's `.bin` (FILE "name" BINARY, relative to the cue): resolve it, else
   the path is the image itself. */
static char cd_bin_path[1024];
/* Compares two file names without case. */
static int cd_ieq(const char *a, const char *b) {
    while (*a && *b && (*a | 32) == (*b | 32)) a++, b++;
    return !*a && !*b;
}
/* Tells whether a name has an ending, without case. */
static int cd_iends(const char *a, const char *e) {
    size_t n = strlen(a),
           m = strlen(e);
    return n >= m && cd_ieq(a + n - m, e);
}
/* Looks for the disc's image when the name in the .cue does not exist. */
static const char *cd_cue_fallback(const char *dir, const char *cuename, const char *want) {
    static char found[512];
    char stem[512], only[512] = "";
    int nimg = 0, hit = 0;
    snprintf(stem, sizeof stem, "%s", cuename);
    if (strlen(stem) > 4) strcpy(stem + strlen(stem) - 4, ".bin");
    DIR *d = opendir(dir);
    if (!d) return 0;
    struct dirent *e;
    while ((e = readdir(d))) {
        const char *n = e->d_name;
        if (cd_ieq(n, want)) {
            snprintf(found, sizeof found, "%s", n);
            hit = 2;
            break;
        }
        if (cd_ieq(n, stem) && hit < 1) {
            snprintf(found, sizeof found, "%s", n);
            hit = 1;
        }
        if (cd_iends(n, ".bin") || cd_iends(n, ".img") || cd_iends(n, ".iso")) {
            nimg++;
            snprintf(only, sizeof only, "%s", n);
        }
    }
    closedir(d);
    if (hit) return found;
    if (nimg == 1) {
        snprintf(found, sizeof found, "%s", only);
        return found;
    }
    return 0;
}
/* Finds the image file named in a .cue file. */
static const char *cd_resolve_cue(const char *path) {
    int n = 0;
    while (path[n]) n++;
    if (n < 4 || (path[n - 4] != '.') || ((path[n - 3] | 32) != 'c') || ((path[n - 2] | 32) != 'u') ||
        ((path[n - 1] | 32) != 'e')) return path;
    FILE *f = fopen(path, "rb");
    if (!f) return path;
    static char cue[8192];
    int len = (int)fread(cue, 1, sizeof cue - 1, f);
    fclose(f);
    if (len < 0) len = 0;
    cue[len] = 0;
    /* first FILE "..." line (the data track is track 1) */
    for (int i = 0; i + 5 < len; i++) {
        if ((i == 0 || cue[i - 1] == '\n' || cue[i - 1] == ' ' || cue[i - 1] == '\t') &&
            (cue[i] | 32) == 'f' && (cue[i + 1] | 32) == 'i' && (cue[i + 2] | 32) == 'l' && (cue[i + 3] | 32) == 'e' &&
            (cue[i + 4] == ' ' || cue[i + 4] == '\t')) {
            int j = i + 5;
            while (cue[j] == ' ' || cue[j] == '\t') j++;
            char name[512];
            int k = 0;
            if (cue[j] == '"') {
                j++;
                while (cue[j] && cue[j] != '"' && k < 511) name[k++] = cue[j++];
            } else
                while (cue[j] && cue[j] != ' ' && cue[j] != '\t' && cue[j] != '\r' && cue[j] != '\n' && k < 511)
                    name[k++] = cue[j++];
            name[k] = 0;
            if (!k) break;
            /* directory of the cue */
            int dir = n;
            while (dir > 0 && path[dir - 1] != '/' && path[dir - 1] != '\\') dir--;
            int o = 0;
            int absolute = name[0] == '/' || name[0] == '\\' || (name[0] && name[1] == ':');   /* C:\... on Windows */
            if (!absolute) for (int q = 0; q < dir && o < 1000; q++) cd_bin_path[o++] = path[q];
            for (int q = 0; name[q] && o < 1020; q++) cd_bin_path[o++] = name[q];
            cd_bin_path[o] = 0;
            FILE *t = fopen(cd_bin_path, "rb");
            if (t) {
                fclose(t);
                port_printf("[port] cue sheet %s -> %s\n", path, cd_bin_path);
                return cd_bin_path;
            }
            /* the FILE name does not match a file next to the cue (a renamed .bin, "Tombi!.bin" vs "Tombi.bin", another
               case, a copy the Android launcher saved under its display name): the same name in another case, else
               <cue name>.bin, else the only .bin / .img / .iso in the cue's folder */
            char want[512];
            snprintf(want, sizeof want, "%s", name);
            {
                int b = (int)strlen(want);
                while (b > 0 && want[b - 1] != '/' && want[b - 1] != '\\') b--;
                memmove(want, want + b, strlen(want + b) + 1);
            }
            char dir_buf[1024];
            snprintf(dir_buf, sizeof dir_buf, "%.*s", dir ? dir : 1, dir ? path : ".");
            const char *alt = cd_cue_fallback(dir_buf, path + dir, want);
            if (alt) {
                snprintf(cd_bin_path, sizeof cd_bin_path, "%.*s%s", dir, path, alt);
                port_printf("[port] cue sheet %s: FILE \"%s\" not found, using %s\n", path, name, cd_bin_path);
                return cd_bin_path;
            }
            port_printf("[port] cue sheet %s -> %s (not found)\n", path, cd_bin_path);
            return cd_bin_path;
        }
    }
    port_printf("[port] %s: no FILE line found in the cue sheet\n", path);
    return path;
}
static const char *cd_image_path = "(none)";
static long long cd_image_size;
static int cd_sector_count;
int port_trace_cd;                     /* --trace-cd: every Setloc and read */
/* --fast-load (port/fixes.txt, src/cdLoadTask.c): the loader task's step that moved its state on is followed by the next
   one in the same vblank, not one vblank later (the CD here answers at once: a file loads in one vblank instead of
   6-8).  A step that did not move (an empty queue, a retry) waits for the vblank as before, and so does the step after
   a file (state 6, on to the next one in the queue): the game reuses read buffers between files (the title's files go
   to one buffer that another task empties a vblank later), so a whole queue in one vblank overwrote the title's
   pictures before they were taken (seen on i386 with --skip-movies).  4096 steps in a row at most. */
int port_fast_load;
static int cdl_s0 = -1, cdl_s1 = -1, cdl_run;
/* Notes the loading state, to measure waits. */
void port_cdl_mark(int s0, int s1) {
    cdl_s0 = s0 & 0xFFFF;
    cdl_s1 = s1 & 0xFFFF;
}
/* Tells whether a loading wait can be cut short with fast loading. */
int port_cdl_wait(int s0, int s1) {
    if (port_fast_load && cdl_s0 != 6 && ((s0 & 0xFFFF) != cdl_s0 || (s1 & 0xFFFF) != cdl_s1) && ++cdl_run < 4096)
        return 0;
    cdl_run = 0;
    return 1;
}

/* ---- the data/ folder (tools/extract_data.py, docs/PORT.md "Running without the disc image"): every file of the
   disc at its path, plus data/_disc/<lba>.raw for the sectors no file covers.  manifest.txt maps each range of
   LBAs to a file and says how its sectors are stored: 2048 (user data only, the Form 1 files) or 2352 (raw sectors:
   the movies, whose Form 2 audio and subheaders must survive).  A read of lba n looks its range up (bsearch over
   the ranges, sorted by LBA) and reads the file at the sector's offset; a 2340-byte (raw) read of a 2048-stored
   sector is synthesised (zero header and subheader, the data at +12), and a sector past the end of a file or
   outside every range reads as zeros (logged once per request).  cd_raw is set: the St ring asks for raw
   sectors and skips audio by submode exactly as with a raw image. */
typedef struct {
    int lba, sectors, stored;
    unsigned bytes;
    char *path;
    FILE *fp;
} CdRange;
static CdRange *cd_ranges;
static int cd_nranges;
static char cd_data_dir[1024];
static int cd_data;                    /* 1: reads come from the data/ folder, not from cd_fp */
static int cd_data_open_count;
/* Full path of a file of the data folder. */
static const char *port_data_fullpath(const char *rel) {
    static char buf[2048];
    snprintf(buf, sizeof buf, "%s/%s", cd_data_dir, rel);
    return buf;
}
/* Finds the extracted file that holds a disc sector. */
static CdRange *cd_range_of(int lba) {
    int lo = 0,
        hi = cd_nranges - 1;
    while (lo <= hi) {
        int m = (lo + hi) / 2;
        if (lba < cd_ranges[m].lba) hi = m - 1;
        else if (lba >= cd_ranges[m].lba + cd_ranges[m].sectors) lo = m + 1;
        else return &cd_ranges[m];
    }
    return 0;
}
/* at most 8 files open at a time (the game alternates between a handful: the area, the load lists, a movie) */
static CdRange *cd_open_ranges[8];
static int cd_open_next;
/* Opens that file, closing the one unused for longest when too many are open. */
static FILE *cd_range_file(CdRange *r) {
    if (r->fp) return r->fp;
    CdRange *old = cd_open_ranges[cd_open_next];
    if (old && old->fp) {
        fclose(old->fp);
        old->fp = 0;
    }
    r->fp = fopen(port_data_fullpath(r->path), "rb");
    if (!r->fp) {
        port_printf("[port] data: cannot open %s (os error %d)\n", port_data_fullpath(r->path), port_last_error());
        return 0;
    }
    cd_open_ranges[cd_open_next] = r;
    cd_open_next = (cd_open_next + 1) % 8;
    cd_data_open_count++;
    return r->fp;
}
/* Uses a folder of extracted files instead of a disc image. */
int port_cd_open_data(const char *dir) {
    snprintf(cd_data_dir, sizeof cd_data_dir, "%s", dir);
    FILE *f = fopen(port_data_fullpath("manifest.txt"), "rb");
    if (!f) return -1;
    static char line[1200];
    if (!fgets(line, sizeof line, f) || strncmp(line, "tombi-data ", 11)) {
        port_printf("[port] data: %s is not a tombi-data manifest\n", port_data_fullpath("manifest.txt"));
        fclose(f);
        return -1;
    }
    int cap = 0;
    char sha[48] = "", boot_sha[48] = "", serial[32] = "", boot[64] = "";
    cd_nranges = 0;
    while (fgets(line, sizeof line, f)) {
        if (!strncmp(line, "sectors ", 8)) cd_sector_count = atoi(line + 8);
        else if (!strncmp(line, "main0_sha1 ", 11)) { sscanf(line + 11, "%47s", sha); }
        else if (!strncmp(line, "boot_sha1 ", 10)) { sscanf(line + 10, "%47s", boot_sha); }
        else if (!strncmp(line, "serial ", 7)) { sscanf(line + 7, "%31s", serial); }
        else if (!strncmp(line, "boot ", 5)) { sscanf(line + 5, "%63s", boot); }
        else if (!strncmp(line, "file ", 5)) {
            int lba, n, stored;
            unsigned bytes;
            char path[1024];
            if (sscanf(line + 5, "%d %d %d %u %1023[^\r\n]", &lba, &n, &stored, &bytes, path) != 5) continue;
            if (stored != 2048 && stored != 2352) {
                port_printf("[port] data: manifest: unsupported sector size %d for %s\n", stored, path);
                continue;
            }
            if (cd_nranges == cap) {
                cap = cap ? cap * 2 : 256;
                cd_ranges = realloc(cd_ranges, cap * sizeof *cd_ranges);
            }
            CdRange *r = &cd_ranges[cd_nranges++];
            r->lba = lba;
            r->sectors = n;
            r->stored = stored;
            r->bytes = bytes;
            r->fp = 0;
            r->path = malloc(strlen(path) + 1);
            strcpy(r->path, path);
        }
    }
    fclose(f);
    /* sorted by LBA (the manifest is written sorted; make sure, bsearch depends on it) */
    for (int i = 1; i < cd_nranges; i++) for (int j = i; j > 0 && cd_ranges[j].lba < cd_ranges[j - 1].lba; j--) {
        CdRange t = cd_ranges[j];
        cd_ranges[j] = cd_ranges[j - 1];
        cd_ranges[j - 1] = t;
    }
    if (!cd_nranges) {
        port_printf("[port] data: %s lists no file\n", port_data_fullpath("manifest.txt"));
        return -1;
    }
    cd_data = 1;
    cd_raw = 1;
    cd_image_path = cd_data_dir;
    if (!cd_sector_count) cd_sector_count = cd_ranges[cd_nranges - 1].lba + cd_ranges[cd_nranges - 1].sectors;
    cd_image_size = (long long)cd_sector_count * 2352;
    /* the game version of the folder: the boot executable's sha1 (tools/extract_data.py; an older manifest has
       MAIN0's only).  This binary is one version's (its data image and every address come from that version's
       executable): a folder of another known version is refused, an unknown one is only warned about, as before */
    if (!boot_sha[0]) snprintf(boot_sha, sizeof boot_sha, "%s", sha);
    {
        static const struct {
            const char *sha1, *serial, *name;
        } known[] = {
            {"bec8dc5f4116f5e497f2337eef8c523ff6dee8fc", "SCES-01331", "Tombi! (PAL)"},
            {"81cbc79f0230aeb4252e058039f47ac95a777f5a", "SCUS-94236", "Tomba! (USA)"},
            {"07d577698ad31ec1a69b9d7b80a7c3f90b650888", "SLPS-01144", "Ore! Tomba (Japan)"}};
        for (int i = 0; i < (int)(sizeof known / sizeof known[0]); i++)
            if (!strcmp(boot_sha, known[i].sha1) && strcmp(known[i].sha1, PORT_BOOT_SHA1))
                port_fatal("%s holds the disc %s %s, but this build of the port runs %s only (its executable %s): use "
                           "the port's %s build, or extract a %s disc (tools/extract_data.py)", cd_data_dir,
                           known[i].serial, known[i].name, PORT_VERSION_SERIAL, PORT_BOOT_FILE, known[i].serial,
                           PORT_VERSION_SERIAL);
    }
    port_printf("[port] data: %s (%d files, from manifest; %d sectors, %s sha1 %.8s%s%s)\n", cd_data_dir, cd_nranges,
                cd_sector_count, PORT_VERSION_PAL ? "MAIN0" : boot[0] ? boot : "boot", boot_sha, serial[0] ? ", " : "",
                serial);
    if (strcmp(boot_sha, PORT_BOOT_SHA1))
        port_printf("[port] warning: NOT the release this build runs (%s, %s sha1 %.8s)\n", PORT_VERSION_SERIAL,
                    PORT_BOOT_FILE, PORT_BOOT_SHA1);
    /* self-check: the game executable must be there (the port's own image was built from it) */
    {
        FILE *m = fopen(port_data_fullpath(PORT_BOOT_FILE), "rb");
        if (!m) port_printf("[port] warning: %s has no %s\n", cd_data_dir, PORT_BOOT_FILE);
        else fclose(m);
    }
    return 0;
}
/* Reads a sector from the extracted files. */
static int cd_data_read_sector(int lba, u8 *d, int bytes) {
    CdRange *r = cd_range_of(lba);
    if (!r) return -2;                                     /* outside every range */
    long long sec = lba - r->lba;
    if (r->stored == 2352) {
        long long off = sec * 2352 + (bytes == 2048 ? 24 : 12);
        if (off + bytes > (long long)r->bytes) return -2;
        FILE *f = cd_range_file(r);
        if (!f) return -1;
        int got = port_pread(f, d, bytes, off);
        if (got < 0 || (got < bytes && ferror(f))) return -1;
        clearerr(f);
        /* shrunk file: zero padding */
        if (got < bytes) memset(d + (got > 0 ? got : 0), 0, bytes - (got > 0 ? got : 0));
        return 0;
    }
    /* stored as 2048-byte user data: the whole last sector exists on the disc as data + zero padding */
    long long off = sec * 2048;
    int avail = off >= (long long)r->bytes ? 0
                : (int)((long long)r->bytes - off > 2048 ? 2048 : (long long)r->bytes - off);
    u8 *user = bytes == 2048 ? d : d + 12;
    if (bytes != 2048) memset(d, 0, bytes);
    /* the file on disk may be shorter than the manifest says (a patched file that shrank, e.g. a WFM with fewer
       glyphs): the disc would still deliver whole sectors, so a short read is zero padding, not a failure */
    if (avail) {
        FILE *f = cd_range_file(r);
        if (!f) return -1;
        int got = port_pread(f, user, avail, off);
        if (got < 0) {
            if (ferror(f)) return -1;
            got = 0;
        }
        if (got < avail && ferror(f)) return -1;
        clearerr(f);
        avail = got;
    }
    if (avail < 2048) memset(user + avail, 0, 2048 - avail);
    return 0;
}
/* The sector size comes from the image itself: a raw (2352) image starts with the 12-byte sync
   00 FF*10 00, a cooked (2048) ISO has the primary volume descriptor "\1CD001" at 16*2048. The file size
   alone is ambiguous (an image with a trailing audio track or a cue-less multi-track dump is not a multiple
   of 2352 and was read as 2048 before, which gives garbage directories and bogus load records). */
static int cd_chd;                     /* 1: reads come from a .chd (shims/cd_chd.c) */
int port_cd_open(const char *path) {
    path = cd_resolve_cue(path);
    if (cd_iends(path, ".chd")) {
        char err[256] = "";
        if (port_chd_open(path, &cd_sector_count, err, sizeof err)) {
            port_printf("[port] %s: %s\n", path, err);
            return -1;
        }
        cd_chd = 1;
        cd_raw = 1;
        cd_image_path = path;
        cd_image_size = (long long)cd_sector_count * 2352;
        port_printf("[port] disc image %s: CHD, %d raw 2352 sectors\n", path, cd_sector_count);
        u8 sec[2048];
        if (port_cd_read_sectors(16, 1, sec, 2048) || sec[0] != 1 || sec[1] != 'C' || sec[2] != 'D')
            port_printf("[port] warning: sector 16 of %s is not an ISO9660 primary volume descriptor\n", path);
        return 0;
    }
    cd_fp = fopen(path, "rb");
    if (!cd_fp) return -1;
    cd_image_path = path;
    fseeko(cd_fp, 0, SEEK_END);
    long long n = cd_image_size = ftello(cd_fp);
    u8 head[16] = { 0 }, pvd[8] = { 0 };
    port_pread(cd_fp, head, 16, 0);
    static const u8 sync[12] = { 0, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 0 };
    int has_sync = 1;
    for (int i = 0; i < 12; i++) if (head[i] != sync[i]) has_sync = 0;
    int has_pvd = port_pread(cd_fp, pvd, 8, 16 * 2048) == 8 && pvd[1] == 'C' && pvd[2] == 'D' && pvd[3] == '0'
                  && pvd[4] == '0' && pvd[5] == '1';
    /* sizes stay below 2^32 (a CD is at most ~800 MB); the freestanding runtime has no 64-bit division helper */
    unsigned size32 = n > 0xFFFFFFFFll ? 0xFFFFFFFFu : (unsigned)n;
    unsigned rest = size32 % 2352;
    cd_raw = has_sync ? 1 : has_pvd ? 0 : rest == 0;
    cd_sector_count = (int)(size32 / (cd_raw ? 2352 : 2048));
    port_printf("[port] disc image %s: %lld bytes, %s sectors (%d), %s\n", path, n, cd_raw ? "raw 2352" : "cooked 2048",
                cd_sector_count, has_sync ? "sync pattern found"
                                 : has_pvd ? "ISO9660 PVD at 16*2048"
                                 : cd_raw ? "no sync pattern: size is a multiple of 2352"
                                          : "no sync pattern, no PVD: assumed cooked");
    if (cd_raw && rest)
        port_printf("[port] warning: %u trailing bytes beyond the last raw sector (several tracks in one file?)\n",
                    rest);
    /* self-check: sector 16 is the primary volume descriptor */
    u8 sec[2048];
    if (port_cd_read_sectors(16, 1, sec, 2048) || sec[0] != 1 || sec[1] != 'C' || sec[2] != 'D' || sec[3] != '0'
        || sec[4] != '0' || sec[5] != '1')
        port_printf("[port] warning: sector 16 of %s is not an ISO9660 primary volume descriptor (%02x %02x %02x %02x "
                    "%02x %02x): wrong sector size or not a data track image\n", path, sec[0], sec[1], sec[2], sec[3],
                    sec[4], sec[5]);
    else if (port_verbose || port_trace_cd) port_printf("[port] disc self-check: PVD ok, volume \"%.32s\"\n", sec + 40);
    return 0;
}
/* the disc closed again (the 3DS start screen reads the game's pictures from it before the game opens it itself) */
void port_cd_close(void) {
    if (cd_fp) {
        fclose(cd_fp);
        cd_fp = 0;
    }
    if (cd_chd) {
        port_chd_close();
        cd_chd = 0;
    }
    if (cd_data) {
        for (int i = 0; i < cd_nranges; i++) {
            if (cd_ranges[i].fp) fclose(cd_ranges[i].fp);
            free(cd_ranges[i].path);
        }
        free(cd_ranges);
        cd_ranges = 0;
        cd_nranges = 0;
        cd_data = 0;
        memset(cd_open_ranges, 0, sizeof cd_open_ranges);
        cd_open_next = 0;
    }
    cd_sector_count = 0;
}
int port_tpatch_sector(int lba, unsigned char *d, int bytes);              /* shims/tpatch.c (--text-patch) */
unsigned char *port_tpatch_named(const char *path, unsigned *size);
extern int port_tpatch_count;
static int cd_read_sectors_base(int lba, int count, void *dst, int bytes);
/* Reads sectors of the disc. */
int port_cd_read_sectors(int lba, int count, void *dst, int bytes) {
    if (!port_tpatch_count) return cd_read_sectors_base(lba, count, dst, bytes);
    /* text patches in memory: their sectors from the rebuilt files, runs of the others from the disc / data */
    u8 *d = dst;
    for (int i = 0; i < count;) {
        if (port_tpatch_sector(lba + i, d + (size_t)i * bytes, bytes)) {
            i++;
            continue;
        }
        int j = i + 1;
        while (j < count && !port_tpatch_sector(lba + j, d + (size_t)j * bytes, bytes)) j++;
        if (cd_read_sectors_base(lba + i, j - i, d + (size_t)i * bytes, bytes)) return -1;
        i = j;
    }
    return 0;
}
/* Reads sectors from the image or the extracted files, without patches. */
static int cd_read_sectors_base(int lba, int count, void *dst, int bytes) {
    u8 *d = dst;
    if (cd_data) {
        int holes = 0;
        for (int i = 0; i < count; i++, d += bytes) {
            int rc = cd_data_read_sector(lba + i, d, bytes);
            if (port_trace_cd)
                port_printf("[port] cd: lba %d (%d/%d) %d bytes from data/%s -> %s\n", lba + i, i + 1, count, bytes,
                            cd_range_of(lba + i) ? cd_range_of(lba + i)->path : "(no file)",
                            rc == 0 ? "ok" : rc == -2 ? "zeros" : "FAILED");
            if (rc == -1) {
                port_printf("[port] CD read failed: lba %d, %d bytes from %s/%s (os error %d)\n", lba + i, bytes,
                            cd_data_dir, cd_range_of(lba + i)->path, port_last_error());
                return -1;
            }
            if (rc == -2) {
                memset(d, 0, bytes);
                holes++;
            }
        }
        if (holes)
            port_printf("[port] data: %d of %d sectors from lba %d are outside every file of the manifest (%d "
                        "sectors): read as zeros\n", holes, count, lba, cd_sector_count);
        return 0;
    }
    if (cd_chd) {
        for (int i = 0; i < count; i++, d += bytes) {
            u8 raw[2352];
            int rc = port_chd_read_raw(lba + i, raw);
            if (port_trace_cd)
                port_printf("[port] cd: lba %d (%d/%d) %d bytes from chd -> %s\n", lba + i, i + 1, count, bytes,
                            rc ? "FAILED" : "ok");
            if (rc) {
                port_printf("[port] CD read failed: lba %d of %s (%d sectors)%s\n", lba + i, cd_image_path,
                            cd_sector_count, rc == -2 ? ": beyond the end of the image" : ": chd decode error");
                return -1;
            }
            memcpy(d, raw + (bytes == 2048 ? 24 : 12), bytes);
        }
        return 0;
    }
    if (!cd_fp) {
        port_printf("[port] CD read of lba %d: no disc image open\n", lba);
        return -1;
    }
    /* Sectors come from a read-ahead of 32 (75 KB of the image in one read): a read is a request to the SD card's
       service on a 3DS, milliseconds each, and the game asks sector by sector: an overlay is 170 of them (its menu
       took a second to open and to close), a movie 10 a frame (most of the 160 ms a frame took there).  What the
       read-ahead cannot give (the image's end, an error) falls to the loop below, which reports it. */
    if (!port_trace_cd) {
        static u8 ra[32 * 2352];
        static int ra_lba = -1, ra_n;
        static FILE *ra_fp;
        const int ss = cd_raw ? 2352 : 2048,
                  skip = cd_raw ? (bytes == 2048 ? 24 : 12) : 0;
        int i = 0;
        if (ra_fp != cd_fp) {
            ra_fp = cd_fp;
            ra_lba = -1;
            ra_n = 0;
        }
        while (i < count && bytes <= ss - skip) {
            int l = lba + i;
            if (ra_lba < 0 || l < ra_lba || l >= ra_lba + ra_n) {
                int got = port_pread(cd_fp, ra, 32 * ss, (long long)l * ss);
                ra_lba = l;
                ra_n = got > 0 ? got / ss : 0;
                if (!ra_n) {
                    ra_lba = -1;
                    break;
                }
            }
            memcpy(d + (size_t)i * bytes, ra + (size_t)(l - ra_lba) * ss + skip, bytes);
            i++;
        }
        if (i == count) return 0;
        lba += i;
        count -= i;
        d += (size_t)i * bytes;
    }
    for (int i = 0; i < count; i++) {
        long long off = cd_raw ? (long long)(lba + i) * 2352 + (bytes == 2048 ? 24 : 12) : (long long)(lba + i) * 2048;
        int got = port_pread(cd_fp, d, bytes, off);
        if (port_trace_cd)
            port_printf("[port] cd: lba %d (%d/%d) %d bytes at offset %lld -> %d%s\n", lba + i, i + 1, count, bytes,
                        off, got, got == bytes ? "" : " FAILED");
        if (got != bytes) {
            port_printf("[port] CD read failed: lba %d, %d bytes at offset %lld of %s (%lld bytes = %d sectors of "
                        "%d), got %d (os error %d)%s\n", lba + i, bytes, off, cd_image_path, cd_image_size,
                        cd_sector_count, cd_raw ? 2352 : 2048, got, port_last_error(),
                        lba + i >= cd_sector_count ? ": beyond the end of the image" : "");
            return -1;
        }
        d += bytes;
    }
    return 0;
}
/* A whole file by its ISO path ("EXE/MAIN5.EXE"): the data folder's copy, or the disc's ISO9660 directory
   (the executables are in no file table; SCES_013.31 finds them by name too).  malloc'd, *size set; 0 if absent. */
static int cd_dir_find(int lba, int size, const char *name, int *elba, int *esize, int *isdir) {
    int n = (int)strlen(name);
    for (int s = 0; s < (size + 2047) / 2048; s++) {
        u8 sec[2048];
        if (port_cd_read_sectors(lba + s, 1, sec, 2048)) return 0;
        int p = 0;
        while (p < 2048 && sec[p]) {
            int len = sec[p],
                nl = sec[p + 32];
            const u8 *nm = sec + p + 33;
            int k = nl;
            if (k >= 2 && nm[k - 2] == ';') k -= 2;
            if (k == n && !memcmp(nm, name, n)) {
                *elba = sec[p + 2] | sec[p + 3] << 8 | sec[p + 4] << 16 | sec[p + 5] << 24;
                *esize = sec[p + 10] | sec[p + 11] << 8 | sec[p + 12] << 16 | sec[p + 13] << 24;
                *isdir = sec[p + 25] & 2;
                return 1;
            }
            p += len;
        }
    }
    return 0;
}
/* Reads a whole file of the disc by name, with the patches applied. */
unsigned char *port_cd_read_named(const char *path, unsigned *size) {
    *size = 0;
    {
        unsigned char *t = port_tpatch_named(path, size);
        if (t) return t;
    }
    if (cd_data) {
        FILE *f = fopen(port_data_fullpath(path), "rb");
        if (!f) return 0;
        fseeko(f, 0, SEEK_END);
        long long n = ftello(f);
        fseeko(f, 0, SEEK_SET);
        if (n <= 0 || n > 0x4000000) {
            fclose(f);
            return 0;
        }
        unsigned char *d = malloc((size_t)n + 4);
        if (!d || (long long)fread(d, 1, (size_t)n, f) != n) {
            free(d);
            fclose(f);
            return 0;
        }
        fclose(f);
        *size = (unsigned)n;
        return d;
    }
    if (!cd_fp && !cd_chd) return 0;
    u8 pvd[2048];
    if (port_cd_read_sectors(16, 1, pvd, 2048)) return 0;
    int lba = pvd[158] | pvd[159] << 8 | pvd[160] << 16 | pvd[161] << 24,
        sz = pvd[166] | pvd[167] << 8 | pvd[168] << 16 | pvd[169] << 24,
        isdir = 1;
    char comp[64];
    while (*path) {
        const char *e = strchr(path, '/');
        int n = e ? (int)(e - path) : (int)strlen(path);
        if (n <= 0 || n >= (int)sizeof comp || !isdir) return 0;
        memcpy(comp, path, n);
        comp[n] = 0;
        if (!cd_dir_find(lba, sz, comp, &lba, &sz, &isdir)) return 0;
        path += n;
        if (*path == '/') path++;
    }
    if (isdir || sz <= 0 || sz > 0x4000000) return 0;
    int sectors = (sz + 2047) / 2048;
    unsigned char *d = malloc((size_t)sectors * 2048 + 4);
    if (!d || port_cd_read_sectors(lba, sectors, d, 2048)) {
        free(d);
        return 0;
    }
    *size = (unsigned)sz;
    return d;
}
/* where a file of the disc lies: its first sector and its size (the data/ folder's manifest, or the image's ISO 9660
   directories); 0 when it is not there.  For files rebuilt at run time in place (port_tpatch_add) */
int port_cd_file_place(const char *path, int *lba_out, int *size_out) {
    if (cd_data) {
        for (int i = 0; i < cd_nranges; i++)
            if (cd_ranges[i].path && !strcmp(cd_ranges[i].path, path)) {
                *lba_out = cd_ranges[i].lba;
                *size_out = (int)cd_ranges[i].bytes;
                return 1;
            }
        return 0;
    }
    if (!cd_fp && !cd_chd) return 0;
    u8 pvd[2048];
    if (port_cd_read_sectors(16, 1, pvd, 2048)) return 0;
    int lba = pvd[158] | pvd[159] << 8 | pvd[160] << 16 | pvd[161] << 24,
        sz = pvd[166] | pvd[167] << 8 | pvd[168] << 16 | pvd[169] << 24,
        isdir = 1;
    char comp[64];
    while (*path) {
        const char *e = strchr(path, '/');
        int n = e ? (int)(e - path) : (int)strlen(path);
        if (n <= 0 || n >= (int)sizeof comp || !isdir) return 0;
        memcpy(comp, path, n);
        comp[n] = 0;
        if (!cd_dir_find(lba, sz, comp, &lba, &sz, &isdir)) return 0;
        path += n;
        if (*path == '/') path++;
    }
    if (isdir || sz <= 0) return 0;
    *lba_out = lba;
    *size_out = sz;
    return 1;
}
/* Turns a two-digit BCD byte into a number. */
static int bcd(u8 b) { return (b >> 4) * 10 + (b & 15); }
/* Turns a CD time into a sector number. */
static int loc_to_lba(const u8 *p) { return (bcd(p[0]) * 60 + bcd(p[1])) * 75 + bcd(p[2]) - 150; }
/* Psy-Q libcd: sets up the CD. Always works here. */
int CdInit(void) { return 1; }
/* Psy-Q libcd: resets the CD. Always works here. */
int CdReset(int m) { return 1; }
/* Psy-Q libcd: state of the CD. */
int CdStatus(void) { return 0x02; }
/* Psy-Q libcd: the current mode of the CD. */
int CdMode(void) { return cd_mode; }
/* Setloc parameters come from FILE_LINKS (cdLoadTask: &FILE_LINKS + id * 8, the id of a load record): a position
   beyond the image means a garbage record (on Linux the game never asks past lba 178339), so say where the
   parameter lives. */
extern u8 FILE_LINKS[];
static void cd_readn(void);
static int cd_bad_locs, cd_last_id = -1;       /* the FILE_LINKS id of the last Setloc (-1: not from the table) */
static void cd_check_loc(const u8 *param, int lba) {
    unsigned off = (unsigned)(param - FILE_LINKS);
    int in_table = off < 1119 * 8 && (off & 7) == 0;
    cd_last_id = in_table ? (int)(off / 8) : -1;
    if (port_trace_cd)
        port_printf("[port] cd: Setloc %02x:%02x:%02x -> lba %d (%s %u)\n", param[0], param[1], param[2], lba,
                    in_table ? "FILE_LINKS id" : "param at", in_table ? off / 8 : (unsigned)(unsigned long)param);
    if (lba >= 0 && lba < cd_sector_count) return;
    if (cd_bad_locs++ > 20) return;
    port_printf("[port] CD Setloc %02x:%02x:%02x = lba %d is outside the image (%d sectors): ", param[0], param[1],
                param[2], lba, cd_sector_count);
    if (in_table)
        port_printf("FILE_LINKS[%u] (a load record with that file id is garbage: KUSEG/page-0 reads?)\n", off / 8);
    else port_printf("the parameter is at %p, not in FILE_LINKS (a corrupt CdlLOC)\n", param);
}
/* Psy-Q libcd: sends a command to the CD. */
int CdControl(u8 com, u8 *param, u8 *result) {
    port_trace("CdControl", com);
    if ((com == 2 /* Setloc */ || com == 0x15 || com == 0x16) && param) {
        cd_pos = loc_to_lba(param);
        cd_check_loc(param, cd_pos);
    }
    if (com == 14 /* Setmode */ && param) cd_mode = param[0];
    if (com == 0x13 /* Setfilter */ && param) {
        cd_filter_file = param[0];
        cd_filter_chan = param[1];
    }
    if (com == 0x0B /* Mute */) port_sound_cd_mute(1);
    if (com == 0x0C /* Demute */) port_sound_cd_mute(0);
    if (com == 9 /* Pause */ || com == 8 /* Stop */) {
        extern void port_st_stop(void);
        port_st_stop();
    }
    if (result) result[0] = 0x02;
    if ((com == 6 /* ReadN */ || com == 0x1B /* ReadS */) && cd_ready_cb) cd_readn();
    return 1;
}
/* Psy-Q libcd: sends a command to the CD without waiting for the answer. */
int CdControlF(u8 com, u8 *param) { return CdControl(com, param, 0); }
/* Psy-Q libcd: sends a command to the CD and waits for its end. */
int CdControlB(u8 com, u8 *param, u8 *result) { return CdControl(com, param, result); }
/* Psy-Q libcd: a command is always finished at once. */
int CdSync(int mode, u8 *result) {
    if (result) result[0] = 0x02;
    return 2; /* CdlComplete */
}
/* Psy-Q libcd: checks if data are ready. Always ready here. */
int CdReady(int mode, u8 *result) { return 2; }
/* Psy-Q libcd: function to call when a command ends. */
void *CdSyncCallback(void *f) {
    void *o = cd_sync_cb;
    cd_sync_cb = f;
    return o;
}
/* Psy-Q libcd: function to call when data are ready. */
void *CdReadyCallback(void *f) {
    void *o = cd_ready_cb;
    cd_ready_cb = f;
    return o;
}
/* Psy-Q libcd: function to call when a read ends. */
void *CdReadCallback(void *f) {
    void *o = cd_read_cb;
    cd_read_cb = f;
    return o;
}
static int cd_reads, cd_sectors;
/* A load list (SYS/LD0SYS.BIN, SYS/LD0ARnn.BIN: FILE_LINKS ids 0..19, read into MAIN0's data) and an overlay (an
   area X0nn or a SYSTEM file into the overlay region) carry retail pointers: they become native.  Everything else
   (assets, compressed files in the load buffers) is left as it is. */
/* A sound set's music sequence (MAIN0's sound set lists: a WVD body at a fixed address, then its SEQ right after it,
   0x801F4244..0x801F7264) stays in memory while the area plays, and the area's own files are loaded below it
   afterwards.  The game left 18 KB free under it in the first area; a text patch whose files grew more than that
   (the Armenian test patch: +23.5 KB, the event title font and the dialogue file) loaded its text over the sequence
   and the music stopped (SsSeqOpen on garbage).  With a text patch, a sequence read as a file of its own is kept in
   the port's memory instead and SEQ_DATA points there: the area may then grow up to 0x801FB000 (the Select screen's
   StoreImage buffer), 24 KB more.  Without a patch nothing changes. */
extern char *SEQ_DATA[];
static u8 cd_seq_keep[16][0x3000];
/* Keeps a copy of the music sequence that a text patch would overwrite. */
static void cd_keep_seq(u8 *buf, int n) {
    u8 (*keep)[0x3000] = cd_seq_keep;
    if (!port_tpatch_count || n <= 8 || n > (int)sizeof cd_seq_keep[0] || memcmp(buf, "pQES", 4)) return;
    for (int k = 0; k < 16; k++)
        if ((u8 *)SEQ_DATA[k] == buf) {
            memcpy(keep[k], buf, (size_t)n);
            SEQ_DATA[k] = (char *)keep[k];
            if (port_verbose || port_trace_cd)
                port_printf("[port] cd: sequence %d kept out of the area's memory (%d bytes)\n", k, n);
        }
}
/* After a read into game memory: applies what depends on the loaded file. */
static void cd_after_read(u8 *buf, int n) {
    u8 *lo = (u8 *)port_ram,
       *hi = lo + (PORT_OVL_END - 0x80000000u);
    u8 *olo = (u8 *)port_x000_image;
    if ((buf >= lo && buf < hi) && (cd_last_id >= 0 && cd_last_id < 20 || buf >= olo)) {
        if (buf + n > hi) n = hi - buf;
        /* the language's overlay over its MAIN0 twin, which may be longer than the read */
        if (port_lang && buf >= olo) {
            int c = port_lang_overlay_loaded(buf, n, cd_last_id);
            if (c > n) n = c;
        }
        port_relocate_overlay(buf, n);
    }
}
/* Psy-Q libcd: reads sectors. */
int CdRead(int sectors, u32 *buf, int mode) {
    int bytes = (mode & 0x20) ? 2340 : 2048;
    port_trace("CdRead", sectors);
    if (port_verbose || port_trace_cd)
        port_printf("[port] CdRead lba %d, %d sectors -> %p (frame %d)\n", cd_pos, sectors, buf, port_frame);
    /* G?OVER's record: addr 0 = the overlay buffer */
    if ((u8 *)buf == (u8 *)0x80000000u || !buf) buf = (u32 *)port_x000_image;
    if (port_cd_read_sectors(cd_pos, sectors, buf, bytes)) {
        port_printf("[port] CdRead failed at lba %d (frame %d)\n", cd_pos, port_frame);
        return 0;
    }
    cd_pos += sectors;
    cd_reads++;
    cd_sectors += sectors;
    cd_after_read((u8 *)buf, sectors * bytes);
    if (bytes == 2048) cd_keep_seq((u8 *)buf, sectors * bytes);
    return 1;
}
/* The older libcd's reader (the JP game's cdLoadTask, src/cdLoadTask.c JP branch): CdControlF(CdlReadN) after
   CdReadyCallback(cb); the library calls cb(CdlDataReady) once per sector and cb copies it out with CdGetSector; cb
   ends the read with CdReadyCallback(0) + CdControlF(CdlPause).  The port delivers the whole file at once, inside the
   ReadN command. */
static u8 cd_sector_buf[2340];
static u8 *cd_gs_first;
static int cd_gs_bytes;
/* Psy-Q libcd: copies data out of the sector buffer. */
int CdGetSector(void *madr, int size) {
    if (size < 0 || size > (int)sizeof cd_sector_buf / 4) size = sizeof cd_sector_buf / 4;
    memcpy(madr, cd_sector_buf, (size_t)size * 4);
    if (!cd_gs_first) cd_gs_first = madr;
    cd_gs_bytes += size * 4;
    return 1;
}
/* Runs a continuous read, one sector at a time, with the game's callbacks. */
static void cd_readn(void) {
    int n = 0,
        bytes = (cd_mode & 0x20) ? 2340 : 2048;
    void (*cb)(unsigned char);
    cd_gs_first = 0;
    cd_gs_bytes = 0;
    if (port_verbose || port_trace_cd) port_printf("[port] CdlReadN lba %d (frame %d)\n", cd_pos, port_frame);
    while ((cb = (void (*)(unsigned char))cd_ready_cb) != 0 && n < 0x10000) {
        if (port_cd_read_sectors(cd_pos, 1, cd_sector_buf, bytes)) {
            port_printf("[port] CdlReadN failed at lba %d (frame %d)\n", cd_pos, port_frame);
            cb(5 /* CdlDiskError */);
            break;
        }
        cd_pos++;
        n++;
        cb(1 /* CdlDataReady */);
    }
    cd_reads++;
    cd_sectors += n;
    if (cd_gs_first) cd_after_read(cd_gs_first, cd_gs_bytes);
}
/* Psy-Q libcd: waits for a read. Here it is always done. */
int CdReadSync(int mode, u8 *result) { return 0; }
/* Psy-Q libcd: stops a read. Not needed here. */
int CdReadBreak(void) { return 0; }
/* Psy-Q libcd: volume of the CD sound. Not used here. */
int CdMix(void *att) { return 1; }
/* How many reads and sectors have been read. */
int port_cd_stats(int *sectors) {
    *sectors = cd_sectors;
    return cd_reads;
}
/* ------------------------------------------------------------------ streaming (movies): the St* ring
 * The ring of StSetRing(addr, n) has the real library's layout, so the game's own reader (MovieDecodeFrame,
 * StHEADER fields) works on it: n 32-byte sector headers at addr, then n data slots of 2016 bytes (a video
 * sector's 2048 bytes less its header).  Slot states as in libcd: 0 free, 1 "the next frame starts at slot 0"
 * (a frame never wraps: it is placed at 0 when it does not fit before the end), 2 a complete frame starts here,
 * 3 a sector of the frame being assembled, 4 handed to the game by StGetNext (StFreeRing clears it).
 *
 * There is no CD interrupt: port_st_vblank (called from every vblank) delivers the sectors a double-speed drive
 * reads in one vblank (150 / port_hz) from the disc image into the ring, and StGetNext, when no frame is complete,
 * runs vblanks itself until one is (the CPU spinning in strNext while the interrupts keep coming, as on the
 * console).  Audio (Mode 2 Form 2) sectors go to the SPU's CD input (port_sound_xa_sector, honouring
 * CdlSetfilter when CdlModeSF is set) instead of the ring.  Sectors that are not
 * part of the stream (the file after the movie) end it; the game ends a movie on its own frame count three
 * frames before that.  --skip-movies: StGetNext at once reports a frame past the end of every movie, so
 * moviePlayerTask takes its "movie finished" path (CdMix, StUnSetRing, exitTask) without playing. */
int port_skip_all;        /* --no-movies: --skip-intro, and the game's own movies skipped too */
/* 1 = every movie (--skip-movies), 2 = only those before gameplay starts (--skip-intro: logos, title movie) */
int port_skip_movies;
int port_in_game;         /* set by the overlay loader on the first area overlay (runtime/ovl.c) */
typedef struct {
    u16 id, type, secCount, nSectors;
    u32 frameCount, frameSize;
    u16 width, height;
    u16 nCodes, magic, q, version;
    u32 zero;
} StHEADER;
#define ST_SLOT 2016
static StHEADER *st_ring;
static int st_ring_n;
/* Address of a slot of the movie buffer. */
static u8 *st_slot(int i) { return (u8 *)st_ring + st_ring_n * 32 + i * ST_SLOT; }
/* the writer's slot, the slot of the frame it assembles, the reader's slot */
static int st_wr, st_frame_start, st_rd;
static int st_active, st_ended, st_lba, st_misses, st_frames;
/* vblanks the ring was full (the game not taking frames), the start frame, frames handed out: the pace line of
   port_st_stop */
static int st_full, st_start_vblank, st_handed, st_start_lba;
static int st_budget;                          /* sectors due, in 1/port_hz sector units */
static u32 st_start_frame, st_end_frame;
static int st_mask;
static int st_chunk_expect;
static u32 st_cur_frame;
/* a sector read but not placed yet (the ring was full) */
static u8 st_pending[2340];
static int st_have_pending;
static void (*st_cb_ready)(void), (*st_cb_end)(void);
/* the frame StGetNext handed out, for DecDCTvlc */
static struct {
    u32 *addr;
    int w, h, bytes;
} st_last;
static struct {
    u16 id, type, secCount, nSectors;
    u32 frameCount, frameSize;
    u16 width, height;
} fake_st_header;
static u32 fake_st_frame[16];

/* ---- --movie-audio NAME=FILE.wav: a movie plays FILE (16-bit PCM WAV, mono or stereo, any rate) in place of its XA
   audio: the dubbed intro of a language the disc does not have (docs/PORT.md "Testing languages").  NAME is the
   movie's file ("100_B", or a whole ISO path "MOVIE/100_B.STR").  Every XA sector the stream reads is replaced by
   the PCM of the same time span (2016 stereo frames at 37800 Hz), so the picture and the sound keep the disc's
   own interleave; past the end of FILE the movie is silent.  The video sectors are untouched. */
#define MOVIE_AUDIO_MAX 8
static struct {
    char iso[80], path[1024];
    int state;                         /* 0 not resolved yet, 1 ready, -1 failed (logged once) */
    int lba, sectors;
    s16 *pcm;
    int frames, ch, rate;
} mov_audio[MOVIE_AUDIO_MAX];
static int mov_audio_n;
static int st_repl = -1;               /* the entry of the stream that is playing, -1: the disc's audio */
static long long st_repl_num;          /* the stream's audio time so far, in frames * rate of the replacement */
static int st_repl_pos;
/* Adds a replacement sound track for a movie ("MOVIE=FILE"). */
int port_movie_audio_add(const char *spec) {
    const char *eq = strchr(spec, '=');
    if (!eq || eq == spec || !eq[1] || mov_audio_n >= MOVIE_AUDIO_MAX) return 0;
    int n = (int)(eq - spec);
    char name[64];
    if (n >= (int)sizeof name) return 0;
    memcpy(name, spec, n);
    name[n] = 0;
    if (strchr(name, '/')) snprintf(mov_audio[mov_audio_n].iso, sizeof mov_audio[0].iso, "%s", name);
    else snprintf(mov_audio[mov_audio_n].iso, sizeof mov_audio[0].iso, "MOVIE/%s.STR", name);
    snprintf(mov_audio[mov_audio_n].path, sizeof mov_audio[0].path, "%s", eq + 1);
    mov_audio_n++;
    return 1;
}
/* where a file of the disc is (its first sector and its length in sectors): the data folder's manifest or the ISO
   directory */
static int cd_named_range(const char *path, int *lba, int *sectors) {
    if (cd_data) {
        for (int i = 0; i < cd_nranges; i++)
            if (cd_ranges[i].path && cd_ieq(cd_ranges[i].path, path)) {
                *lba = cd_ranges[i].lba;
                *sectors = cd_ranges[i].sectors;
                return 1;
            }
        return 0;
    }
    if (!cd_fp && !cd_chd) return 0;
    u8 pvd[2048];
    if (port_cd_read_sectors(16, 1, pvd, 2048)) return 0;
    int l = pvd[158] | pvd[159] << 8 | pvd[160] << 16 | pvd[161] << 24,
        sz = pvd[166] | pvd[167] << 8 | pvd[168] << 16 | pvd[169] << 24,
        isdir = 1;
    char comp[64];
    while (*path) {
        const char *e = strchr(path, '/');
        int n = e ? (int)(e - path) : (int)strlen(path);
        if (n <= 0 || n >= (int)sizeof comp || !isdir) return 0;
        memcpy(comp, path, n);
        comp[n] = 0;
        if (!cd_dir_find(l, sz, comp, &l, &sz, &isdir)) return 0;
        path += n;
        if (*path == '/') path++;
    }
    if (isdir || sz <= 0) return 0;
    *lba = l;
    *sectors = (sz + 2047) / 2048;
    return 1;
}
/* the same for the rest of the port (runtime/movie_subs.c) */
int port_cd_file_range(const char *path, int *lba, int *sectors) { return cd_named_range(path, lba, sectors); }
/* Reads a little-endian 32-bit number of a WAV file. */
static unsigned wav_u32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned)p[3] << 24; }
/* IMA ADPCM (WAV format 0x11, 4 bits a sample: a quarter of the PCM's size, the quality of the disc's own XA audio):
   every block starts with a 4-byte header per channel (the first sample, the step index), then 4 bytes per channel
   in turn, 8 samples each, low nibble first */
static const signed char ima_index[16] = {-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8};
static const short ima_step[89] = {
    7,     8,     9,     10,    11,    12,    13,    14,    16,    17,    19,    21,    23,    25,    28,
    31,    34,    37,    41,    45,    50,    55,    60,    66,    73,    80,    88,    97,    107,   118,
    130,   143,   157,   173,   190,   209,   230,   253,   279,   307,   337,   371,   408,   449,   494,
    544,   598,   658,   724,   796,   876,   963,   1060,  1166,  1282,  1411,  1552,  1707,  1878,  2066,
    2272,  2499,  2749,  3024,  3327,  3660,  4026,  4428,  4871,  5358,  5894,  6484,  7132,  7845,  8630,
    9493,  10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
/* Decodes the sound of an IMA ADPCM WAV file. */
static s16 *ima_decode(const u8 *d, unsigned bytes, int ch, int align, int *frames) {
    const int spb = (align / ch - 4) * 2 + 1;
    const unsigned blocks = bytes / align;
    if (spb < 1 || !blocks) return 0;
    s16 *pcm = malloc((size_t)blocks * spb * ch * 2);
    if (!pcm) return 0;
    for (unsigned b = 0; b < blocks; b++) {
        const u8 *blk = d + (size_t)b * align;
        s16 *out = pcm + (size_t)b * spb * ch;
        int pred[2], idx[2];
        for (int c = 0; c < ch; c++) {
            pred[c] = (s16)(blk[c * 4] | blk[c * 4 + 1] << 8);
            idx[c] = blk[c * 4 + 2] > 88 ? 88 : blk[c * 4 + 2];
            out[c] = (s16)pred[c];
        }
        const u8 *p = blk + 4 * ch;
        for (int k = 1; k < spb; k += 8)
            for (int c = 0; c < ch; c++, p += 4)
                for (int j = 0; j < 8; j++) {
                    const int nib = (p[j >> 1] >> ((j & 1) * 4)) & 15,
                              st = ima_step[idx[c]];
                    int diff = st >> 3;
                    if (nib & 1) diff += st >> 2;
                    if (nib & 2) diff += st >> 1;
                    if (nib & 4) diff += st;
                    pred[c] += (nib & 8) ? -diff : diff;
                    if (pred[c] > 32767) pred[c] = 32767;
                    if (pred[c] < -32768) pred[c] = -32768;
                    idx[c] += ima_index[nib];
                    if (idx[c] < 0) idx[c] = 0;
                    if (idx[c] > 88) idx[c] = 88;
                    out[(k + j) * ch + c] = (s16)pred[c];
                }
    }
    *frames = (int)(blocks * spb);
    return pcm;
}
/* a RIFF WAVE file as 16-bit PCM: format 1 (or 0xFFFE extensible with the PCM subtype) at 16 bits, or IMA ADPCM
   (0x11); malloc'd frames, 0 on error */
static s16 *wav_load(const char *path, int *frames, int *ch, int *rate, const char **err) {
    FILE *f = fopen(path, "rb");
    *err = "cannot open the file";
    if (!f) return 0;
    u8 h[12], c[8], fmt[40];
    s16 *pcm = 0;
    int have_fmt = 0, tag = 0, align = 0, fact = 0;
    *err = "not a RIFF WAVE file";
    if (fread(h, 1, 12, f) != 12 || memcmp(h, "RIFF", 4) || memcmp(h + 8, "WAVE", 4)) goto out;
    while (fread(c, 1, 8, f) == 8) {
        unsigned n = wav_u32(c + 4);
        if (!memcmp(c, "fmt ", 4)) {
            unsigned k = n < sizeof fmt ? n : sizeof fmt;
            memset(fmt, 0, sizeof fmt);
            *err = "a short fmt chunk";
            if (n < 16 || fread(fmt, 1, k, f) != k) goto out;
            tag = fmt[0] | fmt[1] << 8;
            if (tag == 0xFFFE && n >= 26) tag = fmt[24] | fmt[25] << 8;
            *ch = fmt[2] | fmt[3] << 8;
            *rate = (int)wav_u32(fmt + 4);
            align = fmt[12] | fmt[13] << 8;
            const int bits = fmt[14] | fmt[15] << 8;
            *err = "not 16-bit PCM or IMA ADPCM, mono or stereo, 8000..96000 Hz";
            if ((*ch != 1 && *ch != 2) || *rate < 8000 || *rate > 96000) goto out;
            if (!(tag == 1 && bits == 16) && !(tag == 0x11 && bits == 4 && align >= 8 * *ch && align % (4 * *ch) == 0))
                goto out;
            have_fmt = 1;
            n -= k;
        } else if (!memcmp(c, "fact", 4) && n >= 4) {
            u8 v[4];
            if (fread(v, 1, 4, f) != 4) break;
            fact = (int)wav_u32(v);
            n -= 4;
        } else if (!memcmp(c, "data", 4)) {
            *err = "the data chunk comes before the fmt chunk";
            if (!have_fmt) goto out;
            long long here = ftello(f);
            fseeko(f, 0, SEEK_END);
            long long left = ftello(f) - here;
            fseeko(f, here, SEEK_SET);
            if (n > left) n = (unsigned)left;      /* (a streamed file: the size field is 0xFFFFFFFF or too long) */
            *err = "no samples";
            if (n > 0x10000000u) goto out;
            if (tag == 1) {
                *frames = (int)(n / (2 * *ch));
                if (*frames <= 0) goto out;
                pcm = malloc((size_t)*frames * 2 * *ch);
                *err = "out of memory or a short read";
                if (!pcm || fread(pcm, 2 * *ch, *frames, f) != (size_t)*frames) {
                    free(pcm);
                    pcm = 0;
                }
            } else {
                u8 *raw = n ? malloc(n) : 0;
                *err = "out of memory or a short read";
                if (raw && fread(raw, 1, n, f) == n) {
                    pcm = ima_decode(raw, n, *ch, align, frames);
                    if (!pcm) *err = "no samples";
                    else if (fact > 0 && fact < *frames) *frames = fact;   /* (the last block is padded) */
                }
                free(raw);
            }
            goto out;
        }
        fseeko(f, (long long)n + (n & 1), SEEK_CUR);
    }
    *err = "no data chunk";
out:
    fclose(f);
    return pcm;
}
/* the subtitles' language of the stream playing (runtime/movie_subs.c): with a replaced audio, the key its file name
   starts with ("pl" for patches/pl_intro.wav, the launchers' name), "" when the name has no "_intro"; NULL: the
   disc's own voice */
const char *port_movie_audio_lang(void) {
    static char key[16];
    if (st_repl < 0) return NULL;
    const char *b = mov_audio[st_repl].path, *q;
    for (q = b; *q; q++) if (*q == '/' || *q == '\\') b = q + 1;
    q = strstr(b, "_intro");
    key[0] = 0;
    if (q && q - b < (int)sizeof key) { memcpy(key, b, q - b); key[q - b] = 0; }
    return key;
}
/* the replacement of the stream that starts at lba (CdRead2), -1 for none; resolved and loaded at its first use */
static int mov_audio_find(int lba) {
    for (int i = 0; i < mov_audio_n; i++) {
        if (mov_audio[i].state == 0) {
            const char *err = "";
            mov_audio[i].state = -1;
            if (!cd_named_range(mov_audio[i].iso, &mov_audio[i].lba, &mov_audio[i].sectors))
                port_printf("[port] --movie-audio: the disc has no %s\n", mov_audio[i].iso);
            else if (!(mov_audio[i].pcm = wav_load(mov_audio[i].path, &mov_audio[i].frames, &mov_audio[i].ch,
                                                   &mov_audio[i].rate, &err)))
                port_printf("[port] --movie-audio: %s: %s\n", mov_audio[i].path, err);
            else {
                mov_audio[i].state = 1;
                port_printf("[port] --movie-audio: %s (lba %d) plays %s: %d frames, %d Hz, %d ch (%d.%d s)\n",
                            mov_audio[i].iso, mov_audio[i].lba, mov_audio[i].path, mov_audio[i].frames,
                            mov_audio[i].rate, mov_audio[i].ch, mov_audio[i].frames / mov_audio[i].rate,
                            mov_audio[i].frames % mov_audio[i].rate * 10 / mov_audio[i].rate);
            }
        }
        if (mov_audio[i].state == 1 && lba >= mov_audio[i].lba && lba < mov_audio[i].lba + mov_audio[i].sectors)
            return i;
    }
    return -1;
}
/* the stream read an XA sector of that coding: the replacement's PCM of the same time span */
static void mov_audio_sector(int coding) {
    const int xa_rate = (coding & 4) ? 18900 : 37800,
              xa_frames = (coding & 1) ? 2016 : 4032;
    const int rate = mov_audio[st_repl].rate;
    st_repl_num += (long long)xa_frames * rate;
    int end = (int)(st_repl_num / xa_rate),
        n = end - st_repl_pos,
        have = mov_audio[st_repl].frames - st_repl_pos;
    if (have < 0) have = 0;
    if (have > n) have = n;
    if (have > 0)
        port_sound_xa_pcm(mov_audio[st_repl].pcm + (size_t)st_repl_pos * mov_audio[st_repl].ch, have,
                          mov_audio[st_repl].ch, rate);
    if (n - have > 0) port_sound_xa_pcm(0, n - have, 2, rate);
    st_repl_pos = end;
}
/* Logs a movie sector. */
static void st_log_sector(const StHEADER *h) {
    if (port_verbose >= 2 || port_trace_cd)
        port_printf("[port] st: lba %d frame %u chunk %u/%u %ux%u v%u q%u size %u (frame %d)\n", st_lba - 1,
                    h->frameCount, h->secCount, h->nSectors, h->width, h->height, h->version, h->q, h->frameSize,
                    port_frame);
}
/* place one sector in the ring: 1 = consumed (placed or skipped), 0 = the ring is full (kept pending) */
static int st_deliver(void) {
    if (!st_have_pending) {
        int bytes = cd_raw ? 2340 : 2048;
        if (port_cd_read_sectors(st_lba, 1, st_pending, bytes)) {
            st_ended = 1;
            return 0;
        }
        st_lba++;
        st_have_pending = 1;
        if (cd_raw) {
            /* 4-byte header, 8-byte subheader: file, channel, submode, coding */
            u8 submode = st_pending[6];
            /* Form 2 / audio: XA, to the CD input of the SPU, not to the ring */
            if (submode & 0x24) {
                if ((submode & 4)
                    && (!(cd_mode & 0x08) || (st_pending[4] == cd_filter_file && st_pending[5] == cd_filter_chan)))
{
                    if (st_repl >= 0) mov_audio_sector(st_pending[7]);
                    else port_sound_xa_sector(st_pending[7], st_pending + 12);
                }
                st_have_pending = 0;
                return 1;
            }
        }
    }
    const u8 *sec = cd_raw ? st_pending + 12 : st_pending;
    const StHEADER *h = (const StHEADER *)sec;
    if (h->id != 0x160 || h->type != 0x8001 || h->nSectors == 0 || h->secCount >= h->nSectors) {
        st_have_pending = 0;
        if (++st_misses > 64) {
            st_ended = 1;
            port_sound_xa_end();
            if (port_verbose) port_printf("[port] st: stream ended at lba %d (%d frames)\n", st_lba, st_frames);
        }
        return 1;
    }
    st_misses = 0;
    if (st_mask) {                                    /* StSetStream: discard up to the start frame */
        if (h->frameCount != st_start_frame) {
            st_have_pending = 0;
            return 1;
        }
        st_mask = 0;
    }
    if (st_end_frame && h->frameCount >= st_end_frame) {
        st_have_pending = 0;
        st_ended = 1;
        return 1;
    }
    if (h->secCount == 0) {
        int need = h->nSectors;
        if (need > st_ring_n - 1) {
            st_have_pending = 0;
            port_printf("[port] st: a frame of %d sectors does not fit the ring of %d\n", need, st_ring_n);
            return 1;
        }
        if (st_ring_n - st_wr - 1 < need) {           /* does not fit before the end: mark the wrap, start at 0 */
            if (st_ring[st_wr].id != 0) return 0;
            for (int i = 0; i < need; i++) if (st_ring[i].id != 0) return 0;
            st_ring[st_wr].id = 1;
            st_wr = 0;
        } else
            for (int i = 0; i < need; i++) if (st_ring[st_wr + i].id != 0) return 0;
        st_frame_start = st_wr;
        st_chunk_expect = 0;
        st_cur_frame = h->frameCount;
    } else if (h->secCount != st_chunk_expect || h->frameCount != st_cur_frame) {
        /* out of sequence (a sector lost): drop the frame being assembled */
        for (int i = st_frame_start; i < st_wr; i++) st_ring[i].id = 0;
        st_wr = st_frame_start;
        st_chunk_expect = 0;
        st_have_pending = 0;
        return 1;
    }
    st_log_sector(h);
    memcpy(&st_ring[st_wr], h, 32);
    memcpy(st_slot(st_wr), sec + 32, ST_SLOT);
    st_ring[st_wr].id = 3;
    st_wr++;
    st_chunk_expect++;
    st_have_pending = 0;
    if (h->secCount == h->nSectors - 1) {              /* the frame is complete */
        st_ring[st_frame_start].id = 2;
        st_frames++;
        st_frame_start = st_wr;
        if (st_cb_ready) st_cb_ready();
    }
    return 1;
}
/* every vblank: the sectors a double-speed (single-speed without CdlModeSpeed) drive reads in that time: 150 per
 * second (300 KB/s), which is what the XA audio needs (37.8 kHz stereo is one sector in eight) and gives these
 * movies their 15 frames per second (10 sectors per frame) */
void port_st_vblank(void) {
    if (!st_active || !st_ring || st_ended) return;
#ifdef __3DS__
    {   /* by the clock, not by the vblank: the decoder takes more than a vblank's time there, and a movie fed per
           vblank would play in slow motion (6.7 s of logo in 16); late frames are dropped, as the drive drops them */
        static unsigned long long last;
        unsigned long long now = port_time_us(),
                           dt = last && now - last < 200000 ? now - last : 1000000ull / (unsigned)port_hz;
        last = now;
        st_budget += (int)(((cd_mode & 0x80) ? 150 : 75) * dt * (unsigned)port_hz / 1000000ull);
    }
#else
    st_budget += (cd_mode & 0x80) ? 150 : 75;         /* sectors per second: 75 at single speed, 150 at double */
#endif
    /* a full ring's worth at most: the drive would have dropped the rest */
    int cap = port_hz * st_ring_n;
    if (st_budget > cap) st_budget = cap;
    while (st_budget >= port_hz && !st_ended) {
        if (!st_deliver()) {
            st_full++;
            break;
        }
        st_budget -= port_hz;
    }
}
/* --skip-movies (1): every movie; --skip-intro (2): those before the game starts; --logo-only (3): every movie but
   the first stream of the session, the developer's logo (LOGO.STR, 6.7 s) */
static int st_count;
/* Tells whether the current movie has to be skipped. */
static int st_skipped(void) {
    return port_skip_all || port_skip_movies == 1 || (port_skip_movies == 2 && !port_in_game)
           || (port_skip_movies == 3 && st_count > 1);
}
/* Psy-Q libcd: starts reading a movie. */
int CdRead2(int mode) {
    u8 param = (u8)mode;
    st_count++;
    CdControl(14, &param, 0);
    st_active = 1;
    st_ended = 0;
    st_lba = cd_pos;
    st_misses = 0;
    st_budget = 0;
    st_have_pending = 0;
    st_frames = 0;
    st_full = 0;
    st_handed = 0;
    st_start_vblank = port_frame;
    st_start_lba = cd_pos;
    port_sound_xa_reset();
    st_repl = mov_audio_n ? mov_audio_find(cd_pos) : -1;
    st_repl_num = 0;
    st_repl_pos = 0;
    if (st_repl >= 0 && cd_pos > mov_audio[st_repl].lba) {       /* (a stream that starts inside the file: one XA sector in 8) */
        st_repl_num = (long long)((cd_pos - mov_audio[st_repl].lba) / 8) * 2016 * mov_audio[st_repl].rate;
        st_repl_pos = (int)(st_repl_num / 37800);
    }
    {
        extern void port_subs_stream(int, int);
        port_subs_stream(cd_pos, st_skipped());
    }
    if (port_verbose)
        port_printf("[port] st: stream started at lba %d, mode %03x, ring %d sectors (frame %d)%s\n", st_lba, mode,
                    st_ring_n, port_frame, st_skipped() ? ", skipped (--skip-movies/--skip-intro)" : "");
    return 1;
}
/* StUnSetRing / the end of a movie: one line with the pace, so a log from another machine says whether a slow movie
   was fed slowly (few vblanks per frame handed out) or not taken (ring full): 150 sectors per second is ~3.3 vblanks
   per frame of these 15 fps files, 1.7 of the 30 fps ones */
void port_st_stop(void) {
    {
        extern void port_subs_stream_end(void);
        port_subs_stream_end();
    }
    if (st_active)
        port_printf("[port] st: stream stopped at frame %d: %d frames handed out in %d vblanks (%d sectors read, ring "
                    "full on %d vblanks, mode %02x, %d/s)\n", port_frame, st_handed, port_frame - st_start_vblank,
                    st_lba - st_start_lba, st_full, cd_mode, (cd_mode & 0x80) ? 150 : 75);
    if (st_active) {
        extern unsigned long long port_mdec_us[2];
        extern unsigned port_mdec_n[2];
        const unsigned nf = port_mdec_n[0] ? port_mdec_n[0] : 1;
        port_printf("[port] st: decoding: %u frames, ms each: %llu.%llu the codes (DecDCTvlc), %llu.%llu the pictures "
                    "(%u words)\n", port_mdec_n[0], port_mdec_us[0] / nf / 1000, port_mdec_us[0] / nf / 100 % 10,
                    port_mdec_us[1] / nf / 1000, port_mdec_us[1] / nf / 100 % 10, port_mdec_n[1] / nf);
        port_mdec_us[0] = port_mdec_us[1] = 0;
        port_mdec_n[0] = port_mdec_n[1] = 0;
    }
    st_active = 0;
    port_sound_xa_end();
}
/* Stops the movie. */
static void st_stop(void) { port_st_stop(); }
/* a movie stream is running (gpu.c: --zoom-out stays off over a movie) */
int port_movie_streaming(void) { return st_active; }
void StClearRing(void);
/* Psy-Q libcd: memory for the video stream. Not needed here. */
void StSetRing(void *a, int n) {
    st_ring = (StHEADER *)a;
    st_ring_n = n;
    StClearRing();
}
/* Psy-Q libcd: empties the memory of the video stream. Not needed here. */
void StClearRing(void) {
    if (st_ring) for (int i = 0; i < st_ring_n; i++) st_ring[i].id = 0;
    st_wr = st_frame_start = st_rd = 0;
    st_ended = 0;
    st_budget = 0;
    st_have_pending = 0;
    st_chunk_expect = 0;
    st_last.addr = 0;
}
/* Psy-Q libcd: lets go of the memory of the video stream. Not needed here. */
void StUnSetRing(void) {
    /* the ending movie: the port's own card after its last (runtime/movie_subs.c); a movie the player skipped has
       MOVIE_SKIP_REQUEST set (moviePlayerTask) */
    extern unsigned char MOVIE_SKIP_REQUEST;
    extern void port_endcard_hold(int);
    int skipped = MOVIE_SKIP_REQUEST == 1;
    st_stop();
    port_endcard_hold(skipped);
}
/* Psy-Q libcd: sets up a video stream. */
void StSetStream(int mode, u32 start, u32 end, void *f1, void *f2) {
    (void)mode;
    st_mask = 1;
    st_start_frame = start;
    st_end_frame = end;
    st_cb_ready = (void (*)(void))f1;
    st_cb_end = (void (*)(void))f2;
}
/* Psy-Q libcd: sets which part of the movie is wanted. */
void StSetMask(u32 mask, u32 start, u32 end) {
    st_mask = (int)mask;
    st_start_frame = start;
    st_end_frame = end;
}
/* Returns a made-up header that tells the game that the movie is over. */
static int st_end_header(void **a, void **b) {
    fake_st_header.frameCount = 0x7FFFFFFF;
    fake_st_header.width = 320;
    fake_st_header.height = 240;
    *a = fake_st_frame;
    *b = &fake_st_header;
    if (st_cb_end) st_cb_end();
    return 0;
}
/* Psy-Q libcd: gives the next frame of the video stream. */
int StGetNext(void **a, void **b) {
    if (st_skipped() || !st_ring) {
        if (port_verbose) port_printf("[port] movie skipped (StGetNext reports the last frame)\n");
        return st_end_header(a, b);
    }
    for (;;) {
        if (st_ring[st_rd].id == 1) {
            st_ring[st_rd].id = 0;
            st_rd = 0;
        }
        if (st_ring[st_rd].id == 2) {
            st_ring[st_rd].id = 4;
            *a = st_slot(st_rd);
            *b = &st_ring[st_rd];
            st_last.addr = (u32 *)*a;
            st_last.w = st_ring[st_rd].width;
            st_last.h = st_ring[st_rd].height;
            st_last.bytes = st_ring[st_rd].nSectors * ST_SLOT;
            st_handed++;
            {
                extern void port_subs_frame(int);
                port_subs_frame((int)st_ring[st_rd].frameCount);
            }
            if ((int)st_ring[st_rd].frameSize > 0 && (int)st_ring[st_rd].frameSize < st_last.bytes)
                st_last.bytes = st_ring[st_rd].frameSize;
            return 0;
        }
        if (!st_active || st_ended) {
            if (port_verbose)
                port_printf("[port] st: no more frames (%s), StGetNext reports the last frame (frame %d)\n",
                            st_active ? "stream ended" : "no stream", port_frame);
            return st_end_header(a, b);
        }
        port_vblank_nested++;
        port_vblank();              /* the drive keeps reading while the game spins here */
        port_vblank_nested--;
    }
}
/* Psy-Q libcd: gives back a frame of the video stream. */
int StFreeRing(void *base) {
    if (!st_ring || base == (void *)fake_st_frame) return 0;
    int i = (int)(((u8 *)base - st_slot(0)) / ST_SLOT);
    if (i < 0 || i >= st_ring_n || st_ring[i].id != 4) return 1;
    int n = st_ring[i].nSectors;
    for (int k = 0; k < n && i + k < st_ring_n; k++) st_ring[i + k].id = 0;
    st_rd = i + n;
    if (st_rd >= st_ring_n) st_rd = 0;
    return 0;
}
/* the size of the frame DecDCTvlc is decoding (mdec.c): 0 when bs is not the frame StGetNext handed out */
int port_st_frame_dims(const void *bs, int *w, int *h, int *bytes) {
    /* the end placeholder: no picture */
    if (bs == (const void *)fake_st_frame) {
        *w = *h = 0;
        *bytes = sizeof fake_st_frame;
        return 1;
    }
    if (!st_last.addr || bs != (const void *)st_last.addr) return 0;
    *w = st_last.w;
    *h = st_last.h;
    *bytes = st_last.bytes;
    return 1;
}
/* (MDEC: shims/mdec.c) */

/* (sound: shims/sound.c) */

/* the rewind action (runtime/rewind.c): the CD's place, mode and callbacks, the vblank handlers, the sequences kept
   out of the area's memory, the rebuilt event title's layout */
void port_psyq_rw(void) {
    port_rw_add(&cd_pos, sizeof cd_pos, PORT_RW_PLAIN, "cd_pos");
    port_rw_add(&cd_ready_cb, sizeof cd_ready_cb, PORT_RW_PLAIN, "cd_ready_cb");
    port_rw_add(&cd_sync_cb, sizeof cd_sync_cb, PORT_RW_PLAIN, "cd_sync_cb");
    port_rw_add(&cd_read_cb, sizeof cd_read_cb, PORT_RW_PLAIN, "cd_read_cb");
    port_rw_add(&cd_mode, sizeof cd_mode, PORT_RW_PLAIN, "cd_mode");
    port_rw_add(&cd_filter_file, sizeof cd_filter_file, PORT_RW_PLAIN, "cd_filter_file");
    port_rw_add(&cd_filter_chan, sizeof cd_filter_chan, PORT_RW_PLAIN, "cd_filter_chan");
    port_rw_add(&cd_last_id, sizeof cd_last_id, PORT_RW_PLAIN, "cd_last_id");
    port_rw_add(&vsync_cb, sizeof vsync_cb, PORT_RW_PLAIN, "vsync_cb");
    port_rw_add(&port_vsync_event_fn, sizeof port_vsync_event_fn, PORT_RW_PLAIN, "vsync_event");
    port_rw_add(cd_seq_keep, sizeof cd_seq_keep, PORT_RW_PLAIN, "kept sequences");
    port_rw_add(civ_title_recs, sizeof civ_title_recs, PORT_RW_PLAIN, "civ title");
    port_rw_add(&port_civ_title_civ, sizeof port_civ_title_civ, PORT_RW_PLAIN, "civ title flag");
}
/* a movie stream is running (no rewind state now) */
int port_st_busy(void) { return st_active; }
