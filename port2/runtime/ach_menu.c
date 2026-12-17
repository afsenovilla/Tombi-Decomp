/* The achievements screen (port only; the user's request, 2026-12-17: "see which achievements I have and which I miss
 * from the pause menu, a menu like the inventory, with info and progress").
 *
 * Where: the Select menu (Item / Event / Status / Map) gets a 5th entry under Map when the achievements are on
 * (runtime/launcher_exit.c port_am_select_list draws it in the menu's own font; port/fixes.txt routes Cross on it to
 * port_am_open).  The screen opens over the menu, which stays where it was underneath: Circle, Triangle, Select or
 * Start closes it, and the game sees none of the buttons while it is open (shims/pad.c port_am_pad).
 *
 * What: drawn like the game's sub-screen (stone, wood planks, the cream window, the game's fonts and event icons, all
 * read from the player's disc by runtime/panel_assets.c, as the second-screen panel does).  A plank with the title and
 * "N of 32"; the list, one row per achievement (icon, name, state or count; the unlocked ones with a tick, the others'
 * icons dimmed), scrolled with the D-pad (L1 / R1 a page); a window under it with the selected one: its icon, name,
 * Limited Run's official description (runtime/ach_desc.inc) and how far the game is (a bar with the count, or the
 * event that tells of it and its state).
 *
 * How: the screen is a canvas in game pixels (the display's 240 / 256 rows, as wide as the picture's shape), drawn in
 * the vblank (port_am_vblank, the game's thread, like the panel; only when something changed) and shown by the
 * presenters as an overlay over the whole picture (port_am_overlay: runtime/sdl.c, shims/gpu_gl.c, the wasm2c host
 * through port2/wasm), scaled up by whole multiples with nearest neighbour and then to the picture's size.  Not on
 * the 3DS (its panel draws the shared canvas in a worker thread) nor on the JP build (no achievements there). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port_runtime.h"
#include "panel_assets.h"

typedef unsigned u32;
extern int port_lang;
extern int port_frame, port_verbose;
extern int port_ach_count(void), port_ach_unlocked(int), port_ach_icon(int, int *), port_ach_is_off(void);
extern const char *port_ach_name(int), *port_ach_desc(int);
extern void port_ach_progress(int i, int *cur, int *max, int *ev, int *st);
extern const char *port_panel_event_title(int e);
extern char port_ach_lang[8];

static int open_, sel, top_px, dirty = 1, follow;
static unsigned short prev, swallow;
static int rep_btn, rep_t;

/* ---------------------------------------------------------------- texts */
/* --lang 0..8: English, French, German, Italian, Dutch, Spanish, Portuguese, Swedish, Danish (Latin-1) */
static int L(void) { return PORT_VERSION_USA || port_lang < 0 || port_lang > 8 ? 0 : port_lang; }
static const char *const T_TITLE[9] = { "Achievements", "Succ\xe8s", "Erfolge", "Obiettivi", "Prestaties", "Logros",
                                        "Conquistas", "Prestationer", "Bedrifter" };
static const char *const T_COUNT[9] = { "%d of %d", "%d sur %d", "%d von %d", "%d su %d", "%d van %d", "%d de %d",
                                        "%d de %d", "%d av %d", "%d af %d" };
static const char *const T_GOT[9] = { "Unlocked", "D\xe9" "bloqu\xe9", "Freigeschaltet", "Sbloccato", "Behaald",
                                      "Conseguido", "Desbloqueada", "Uppl\xe5st", "L\xe5st op" };
static const char *const T_LOCKED[9] = { "Locked", "Verrouill\xe9", "Gesperrt", "Bloccato", "Niet behaald",
                                         "Sin conseguir", "Bloqueada", "Ej uppl\xe5st", "Ikke l\xe5st op" };
static const char *const T_ST[3][9] = {
    { "Not started", "Pas commenc\xe9", "Nicht begonnen", "Non iniziato", "Niet begonnen", "Sin empezar",
      "N\xe3o iniciado", "Ej p\xe5" "b\xf6rjad", "Ikke begyndt" },
    { "In progress", "En cours", "Begonnen", "In corso", "Bezig", "En curso", "Em curso", "P\xe5g\xe5r", "I gang" },
    { "Completed", "Termin\xe9", "Abgeschlossen", "Completato", "Voltooid", "Completado", "Conclu\xed" "do", "Klar",
      "Fuldf\xf8rt" } };
static const char *const T_EVENT[9] = { "Event", "\xc9v\xe9nement", "Ereignis", "Evento", "Gebeurtenis", "Evento",
                                        "Evento", "H\xe4ndelse", "Begivenhed" };

/* UTF-8 -> Latin-1 (what the game's fonts are indexed by: panel_charmap.h) */
static void latin1(const char *s, char *o, int n) {
    int k = 0;
    while (*s && k < n - 1) {
        unsigned c = (unsigned char)*s++;
        if (c >= 0xC0 && c < 0xE0 && (*s & 0xC0) == 0x80) c = (c & 31) << 6 | (*s++ & 63);
        else if (c >= 0x80) {
            while ((*s & 0xC0) == 0x80) s++;
            c = '?';
        }
        o[k++] = (char)c;
    }
    o[k] = 0;
}

/* ---------------------------------------------------------------- the open / close and the pad */
static int available(void) {
#if defined(__3DS__)
    return 0;
#else
    if (port_ach_is_off()) return 0;
    pa_init();   /* (the sub-screen's pieces, the fonts and the icons from the disc: the first time only) */
    return pa_ok && pa_font_ok;
#endif
}
int port_am_entry(void) {
    static int known = -1;
    if (known < 0 && !port_ach_is_off()) known = available();
    return known > 0;
}
int port_am_is_open(void) { return open_; }
void port_am_open(void) {
    if (!port_am_entry()) return;
    open_ = 1;
    dirty = 1;
    follow = 1;
    swallow = 0xffff;   /* the Cross that opened it, and whatever else is held, until let go */
    rep_btn = 0;
    if (port_verbose) port_printf("[ach-menu] open (frame %d)\n", port_frame);
}
static void close_(void) {
    open_ = 0;
    swallow = 0xffff;   /* the button that closed it does not reach the menu under it */
    if (port_verbose) port_printf("[ach-menu] closed (frame %d)\n", port_frame);
}
static void move(int d) {
    int n = port_ach_count(), s = sel + d;
    if (s < 0) s = 0;
    if (s > n - 1) s = n - 1;
    if (s != sel) {
        sel = s;
        follow = 1;
        dirty = 1;
    }
}
/* shims/pad.c, every vblank: the buttons held (PSX order, active high); while the screen is open the game gets none,
   and after it closes the buttons still held stay away from the game until they are let go */
void port_am_pad(unsigned short *buttons) {
    unsigned short b = *buttons, press = b & ~prev;
    prev = b;
    swallow &= b;
    if (!open_) {
        *buttons = b & ~swallow;
        return;
    }
    press &= ~swallow;
    *buttons = 0;
    if (press & 0x3009) {   /* Circle, Triangle, Select, Start */
        close_();
        return;
    }
    /* Up / Down (held: again after 18 vblanks, then every 4), L1 / R1 a page */
    int dir = (b & ~swallow & 0x10) ? -1 : (b & ~swallow & 0x40) ? 1 : 0;
    if (press & 0x50) {
        move(dir);
        rep_btn = dir;
        rep_t = 18;
    } else if (dir && dir == rep_btn) {
        if (--rep_t <= 0) {
            move(dir);
            rep_t = 4;
        }
    } else rep_btn = 0;
    if (press & 0x0400) move(-5);
    if (press & 0x0800) move(5);
}

/* ---------------------------------------------------------------- drawing (panel_assets.c, game pixels) */
#define RGB(r, g, b) (0xFF000000u | (u32)(b) << 16 | (u32)(g) << 8 | (u32)(r))
static const u32 C_PINK = RGB(248, 200, 192), C_DARK = RGB(40, 24, 16), C_EDGE = RGB(170, 130, 110),
                 C_WHITE = RGB(250, 246, 230), C_WOODE = RGB(120, 70, 40), C_GREEN = RGB(30, 110, 40),
                 C_SEL = RGB(36, 88, 36), C_MUTED8 = RGB(88, 56, 46),
                 C_RED8 = RGB(136, 24, 16), C_YELLOW = RGB(255, 224, 96), C_GREEN8 = RGB(24, 96, 32),
                 C_SELE = RGB(60, 110, 50), C_EDGE8 = RGB(230, 200, 190);
#define SUB 64, 0
static void stone(int x, int y, int w, int h) { pa_tile(x, y, w, h, SUB, 152, 0, 80, 56, 288, 480); }
static void window_(int x, int y, int w, int h) { pa_nine(x, y, w, h, SUB, 0, 216, 248, 32, 8, 288, 487, 0); }
static void frame_(int x, int y, int w, int h) { pa_nine(x, y, w, h, SUB, 0, 216, 248, 32, 8, 288, 487, 1); }
static void plank(int x, int y, int w) {
    pa_tile(x + 4, y, w - 8, 24, SUB, 193, 128, 31, 24, 288, 481);
    pa_spr(x, y, SUB, 184, 128, 4, 24, 288, 481, 0);
    pa_spr(x + w - 9, y, SUB, 224, 128, 9, 24, 288, 481, 0);
}

/* word wrap in w pixels (never cut: a word longer than the line is split); draws when draw, returns the lines */
static int wrap(int x, int y, int h, int w, int lh, const char *s, u32 body, u32 edge, int draw) {
    char ln[200];
    int n = 0;
    while (*s) {
        while (*s == ' ') s++;
        if (!*s) break;
        int len = 0, brk = 0, lw = 0;
        for (int i = 0; s[i] && i < 199; i++) {
            char c1[2] = { s[i], 0 };
            if ((lw += pa_text_w(h, c1)) > w) break;
            len = i + 1;
            if (s[i + 1] == ' ' || !s[i + 1]) brk = len;
        }
        if (!len) len = 1;
        int take = brk && s[len] ? brk : len;
        memcpy(ln, s, take);
        ln[take] = 0;
        if (draw) pa_text(x, y + n * lh, h, ln, body, edge);
        s += take;
        n++;
    }
    return n ? n : 1;
}

/* a pixel-art tick (unlocked), 9 x 7, in c with a 1 px dark rim */
static void tick(int x, int y, u32 c) {
    static const char *const T[9] = {
        "..........#",
        ".........##",
        "........##.",
        "#......##..",
        "##....##...",
        ".##..##....",
        "..####.....",
        "...##......",
        "...........",
    };
    for (int pass = 0; pass < 2; pass++)
        for (int j = 0; j < 9; j++)
            for (int i = 0; i < 11; i++)
                if (T[j][i] == '#') {
                    if (pass == 0) {
                        for (int dy = -1; dy <= 1; dy++)
                            for (int dx = -1; dx <= 1; dx++) pa_put(x + i + dx, y + j + dy, C_DARK);
                    } else pa_put(x + i, y + j, c);
                }
}
/* a progress bar: a dark rim, the filled part green */
static void bar(int x, int y, int w, int h, int cur, int max) {
    pa_fill(x, y, w, h, C_DARK);
    pa_fill(x + 1, y + 1, w - 2, h - 2, RGB(238, 214, 200));
    int f = max > 0 ? (w - 2) * cur / max : 0;
    if (f > 0) pa_fill(x + 1, y + 1, f, h - 2, RGB(64, 160, 64));
    if (f > 0) pa_fill(x + 1, y + 1, f, 1, RGB(120, 200, 110));
}
/* the icon of achievement i at (x, y) in a box of side bs (centred); dim when locked */
static void icon(int i, int cx, int cy, int flags, int sc) {
    extern int port_ach_art_draw(int i, int x, int y, int side, int grey);
    int side = sc == 2 ? 52 : 28;
    if (port_ach_art_draw(i, cx - side / 2, cy - side / 2, side, (flags & PA_SHADE) != 0)) return;
    int item, n = port_ach_icon(i, &item);
    int fl = flags | (sc == 2 ? PA_X2 : sc == 3 ? PA_X3 : 0);
    if (n < 0) return;
    if (item) pa_item_icon(cx - 8 * sc, cy - 8 * sc, n, fl);
    else pa_event_icon(cx - pa_event_icon_w(n) * sc / 2, cy - pa_event_icon_h(n) * sc / 2, n, fl);
}

/* a row's second line: the state or the count (Latin-1) */
static void row_line(int i, char *b, int n, int *col) {
    int cur, max, ev, st;
    port_ach_progress(i, &cur, &max, &ev, &st);
    if (port_ach_unlocked(i)) {
        snprintf(b, n, "%s", T_GOT[L()]);
        *col = 2;
    } else if (max > 0) {
        snprintf(b, n, T_COUNT[L()], cur, max);
        *col = cur ? 1 : 0;
    } else if (ev >= 0) {
        snprintf(b, n, "%s", T_ST[st > 1 ? 1 : st][L()]);   /* (an event done without the achievement: in progress) */
        *col = st ? 1 : 0;
    } else {
        snprintf(b, n, "%s", T_LOCKED[L()]);
        *col = 0;
    }
}

/* the detail's text of achievement i: desc and the event line (Latin-1); returns its lines, the description's in the
   low byte and the event's (with the state's line) above */
static int detail_lines(int i, int tw, char *desc, char *evl, int *cur, int *max, int *ev, int *st) {
    latin1(port_ach_desc(i), desc, 300);
    port_ach_progress(i, cur, max, ev, st);
    int dl = wrap(0, 0, 8, tw, 10, desc, 0, 0, 0);
    evl[0] = 0;
    if (*ev >= 0 && !(*max > 0 && !port_ach_unlocked(i))) {   /* (a count: its bar says it, not the event) */
        const char *t = port_panel_event_title(*ev);
        snprintf(evl, 200, "%s - %s", T_EVENT[L()], t ? t : "?");
    }
    int el = evl[0] ? wrap(0, 0, 8, tw, 10, evl, 0, 0, 0) + 1 : 0;   /* (+1: the state on a line of its own) */
    return dl | el << 8;
}

static u32 *cv;          /* the canvas */
static int cw, ch;       /* its size this time */
static volatile int want_w = 320;   /* the canvas width for the picture's shape (set by port_am_overlay) */

static void render(void) {
    int W = cw, H = ch, N = port_ach_count(), got = 0;
    char b[400], nm[200];
    for (int i = 0; i < N; i++) got += port_ach_unlocked(i);
    stone(0, 0, W, H);
    /* the title plank, with the count on its right */
    plank(0, 0, W);
    pa_spr(2, 0, SUB, 96, 48, 24, 24, 288, 481, 0);
    pa_spr(W - 26, 0, SUB, 96, 72, 24, 24, 288, 481, 0);
    pa_outline = C_DARK;
    pa_text(W / 2 - pa_text_w(16, T_TITLE[L()]) / 2, 4, 16, T_TITLE[L()], C_WHITE, C_WOODE);
    pa_outline = 0;
    snprintf(b, sizeof b, T_COUNT[L()], got, N);
    pa_text_ol(W - 32 - pa_text_w(16, b), 4, 16, b, C_YELLOW, C_WOODE, C_DARK);
    pa_fill(4, 26, W - 8, H - 30, C_PINK);

    /* the detail window at the bottom (as tall as the tallest one's): the icon at 2x, the description, the event
       that tells of it with its state or, for a count, the bar */
    int dx = 8, dw = W - 16, bs = 52, tx = dx + 8 + bs + 8, tw = dx + dw - 10 - tx;
    int cur, max, ev, st, unl = port_ach_unlocked(sel);
    char desc[300], evl[200];
    int dl = detail_lines(sel, tw, desc, evl, &cur, &max, &ev, &st), el = evl[0] ? dl >> 8 : 0;
    dl &= 255;
    int show_bar = max > 0 && !unl;
    int dh = 0;
    for (int i = 0; i < N; i++) {   /* (as tall as the tallest one's: the list does not jump between rows) */
        char d2[300], e2[200];
        int c2, m2, v2, s2, n = detail_lines(i, tw, d2, e2, &c2, &m2, &v2, &s2);
        int h = 8 + (n & 255) * 10 + (e2[0] ? 4 + (n >> 8) * 10 : 0) + (m2 > 0 && !port_ach_unlocked(i) ? 14 : 0) + 6;
        if (h > dh) dh = h;
    }
    if (dh < bs + 14) dh = bs + 14;
    int dy = H - 4 - dh;
    window_(dx, dy, dw, dh);
    {   /* the icon at 2x in a framed box */
        int bx = dx + 8, by = dy + 7;
        pa_fill(bx, by, bs, bs, RGB(236, 206, 188));
        frame_(bx - 3, by - 3, bs + 6, bs + 6);
        icon(sel, bx + bs / 2, by + bs / 2, PA_OUTLINE | (unl ? 0 : PA_SHADE), 2);
    }
    int y = dy + 8;   /* (the name is the selected row's, right above) */
    wrap(tx, y, 8, tw, 10, desc, C_DARK, C_EDGE8, 1);
    y += dl * 10;
    if (el) {
        y += 4;
        int n1 = wrap(tx, y, 8, tw, 10, evl, C_MUTED8, C_EDGE8, 1);
        pa_text(tx, y + n1 * 10, 8, T_ST[st][L()], st == 2 ? C_GREEN8 : st ? C_RED8 : C_MUTED8, C_EDGE8);
        y += el * 10;
    }
    if (show_bar) {   /* the bar with the count */
        y += 3;
        snprintf(b, sizeof b, T_COUNT[L()], cur, max);
        int bw = pa_text_w(8, b);
        bar(tx, y + 1, tw - bw - 8, 7, cur, max);
        pa_text(tx + tw - bw, y, 8, b, C_DARK, C_EDGE8);
    }

    /* the list: rows of the icon, the name (16 px, wrapped) and the state (8 px) */
    int lx = 8, ly = 30, lw = W - 16, lh = dy - 4 - ly;
    window_(lx, ly, lw, lh);
    int vx = lx + 4, vy = ly + 4, vw = lw - 8, vh = lh - 8;
    static int ry[64];
    int nw = vw - 44 - 20;   /* the name's width: the icon left, the tick / bar right */
    ry[0] = 0;
    for (int i = 0; i < N && i < 63; i++) {
        latin1(port_ach_name(i), nm, sizeof nm);
        ry[i + 1] = ry[i] + 14 + wrap(0, 0, 16, nw, 16, nm, 0, 0, 0) * 16;
    }
    int total = ry[N], sb = total > vh;
    if (follow) {   /* the selected row in view */
        if (ry[sel] < top_px) top_px = ry[sel];
        if (ry[sel + 1] > top_px + vh) top_px = ry[sel + 1] - vh;
        follow = 0;
    }
    if (top_px > total - vh) top_px = total - vh;
    if (top_px < 0) top_px = 0;
    int c0 = pa_clip_x0, c1 = pa_clip_y0, c2 = pa_clip_x1, c3 = pa_clip_y1;
    pa_clip_x0 = vx, pa_clip_y0 = vy, pa_clip_x1 = vx + vw, pa_clip_y1 = vy + vh;
    int rw = vw - (sb ? 6 : 0);
    for (int i = 0; i < N; i++) {
        int t = vy + ry[i] - top_px, h = ry[i + 1] - ry[i];
        if (t + h <= vy || t >= vy + vh) continue;
        int s = i == sel, u = port_ach_unlocked(i), col;
        if (s) pa_fill(vx, t, rw, h - 1, C_SEL);
        icon(i, vx + 18, t + h / 2, u ? 0 : PA_SHADE, 1);
        latin1(port_ach_name(i), nm, sizeof nm);
        int n2 = wrap(vx + 40, t + 1, 16, nw, 16, nm, s ? C_WHITE : u ? C_GREEN : C_DARK, s ? C_SELE : C_EDGE, 1);
        row_line(i, b, sizeof b, &col);
        pa_text(vx + 40, t + 2 + n2 * 16, 8, b, s ? C_WHITE : col == 2 ? C_GREEN8 : col ? C_RED8 : C_MUTED8,
                s ? C_SELE : C_EDGE8);
        if (u) tick(vx + rw - 16, t + h / 2 - 4, RGB(90, 200, 80));
        if (!s && i + 1 < N) pa_fill(vx + 2, t + h - 1, rw - 4, 1, RGB(236, 214, 196));   /* a faint rule */
    }
    pa_clip_x0 = c0, pa_clip_y0 = c1, pa_clip_x1 = c2, pa_clip_y1 = c3;
    if (sb) {   /* the scroll indicator: a thin track, the yellow thumb */
        int x = vx + vw - 4, th = vh * vh / total, ty = vy + (vh - th) * top_px / (total - vh);
        if (th < 8) th = 8;
        pa_fill(x, vy, 3, vh, RGB(220, 190, 170));
        pa_fill(x, ty, 3, th, RGB(200, 150, 40));
    }
}

/* ---------------------------------------------------------------- vblank (the game's thread) and the presenters */
static u32 *ready;           /* the finished canvas */
static int ready_w, ready_h;
static volatile int seq, lock_;
static void lk(void) { while (__sync_lock_test_and_set(&lock_, 1)); }
static void ulk(void) { __sync_lock_release(&lock_); }
extern int port_gpu_display_h(void);

void port_am_vblank(void) {
    static int was_open, last_unl = -1;
    if (!open_) {
        was_open = 0;
        return;
    }
    int H = port_gpu_display_h(), W = want_w, unl = 0;
    if (H < 200 || H > 300) H = 240;
    if (W < 320) W = 320;
    if (W > 1024) W = 1024;
    for (int i = 0; i < port_ach_count(); i++) unl += port_ach_unlocked(i);
    if (!was_open || W != cw || H != ch || unl != last_unl) dirty = 1;
    was_open = 1;
    last_unl = unl;
    if (!dirty) return;
    dirty = 0;
    if (!cv && !(cv = malloc(1024 * 300 * 4))) return;
    u32 *saved = pa_cv;
    int sv[6] = { pa_cw, pa_ch, pa_clip_x0, pa_clip_y0, pa_clip_x1, pa_clip_y1 };
    cw = W, ch = H;
    pa_cv = cv, pa_cw = W, pa_ch = H, pa_clip_x0 = pa_clip_y0 = 0, pa_clip_x1 = W, pa_clip_y1 = H;
    render();
    pa_cv = saved, pa_cw = sv[0], pa_ch = sv[1], pa_clip_x0 = sv[2], pa_clip_y0 = sv[3], pa_clip_x1 = sv[4],
    pa_clip_y1 = sv[5];
    lk();
    if (!ready) ready = malloc(1024 * 300 * 4);
    if (ready) {
        memcpy(ready, cv, (size_t)W * H * 4);
        ready_w = W, ready_h = H;
        seq++;
    }
    ulk();
}

/* the presenters, once a presented frame: the screen as RGBA8 (w x h) to draw at (x, y) of the picture, dw x dh;
   NULL while it is closed */
const unsigned char *port_am_overlay(int pic_w, int pic_h, int *w, int *h, int *changed, int *x, int *y, int *dw,
                                     int *dh) {
    static unsigned char *img;
    static int img_seq = -1, iw, ih, last_pw, last_ph;
    *changed = 0;
    if (!open_ || pic_w <= 0 || pic_h <= 0) return 0;
    {   /* the canvas as wide as the picture's shape: 320 at 4:3 */
        int ww = (int)(240.0 * pic_w / pic_h + 0.5);
        want_w = ww < 320 ? 320 : ww > 1024 ? 1024 : ww;
    }
    lk();
    if (!ready) {
        ulk();
        return 0;
    }
    if (img_seq != seq || last_pw != pic_w || last_ph != pic_h) {
        int k = (pic_h + ready_h - 1) / ready_h;   /* whole multiples, then the presenter's own scale to the picture */
        if (k < 1) k = 1;
        if (k > 6) k = 6;
        while (k > 1 && (size_t)ready_w * k * ready_h * k * 4 > 16u << 20) k--;   /* (at most 16 MB) */
        int nw = ready_w * k, nh = ready_h * k;
        if (nw != iw || nh != ih || !img) {
            free(img);
            img = malloc((size_t)nw * nh * 4);
            iw = nw, ih = nh;
        }
        if (img)
            for (int yy = 0; yy < ready_h; yy++) {
                unsigned char *row = img + (size_t)yy * k * iw * 4;
                for (int xx = 0; xx < ready_w; xx++) {
                    u32 p = ready[yy * ready_w + xx];
                    for (int i = 0; i < k; i++) memcpy(row + ((size_t)xx * k + i) * 4, &p, 4);
                }
                for (int j = 1; j < k; j++) memcpy(row + (size_t)j * iw * 4, row, (size_t)iw * 4);
            }
        img_seq = seq;
        last_pw = pic_w, last_ph = pic_h;
        *changed = 1;
    }
    ulk();
    if (!img) return 0;
    *w = iw, *h = ih, *x = 0, *y = 0, *dw = pic_w, *dh = pic_h;
    return img;
}
