/* The achievements screen (port only; the user's request, 2026-12-17: "see which achievements I have and which I miss
 * from the pause menu, a menu like the inventory, with info and progress"; redesigned the same day at the user's
 * request: "the achievements menu looks cheap", a trophy case in the game's own look, big icons, progress in sight,
 * animated).
 *
 * Where: the Select menu (Item / Event / Status / Map) gets a 5th entry under Map when the achievements are on
 * (runtime/launcher_exit.c port_am_select_list draws it in the menu's own font; port/fixes.txt routes Cross on it to
 * port_am_open).  The screen opens over the menu, which stays where it was underneath: Circle, Triangle, Select or
 * Start closes it, and the game sees none of the buttons while it is open (shims/pad.c port_am_pad).
 *
 * What: drawn with the sub-screen's own pieces read from the player's disc by runtime/panel_assets.c (the stone, the
 * wooden plank, the cream windows of the Status page, the game's 16 / 8 px fonts), as the second-screen panel does:
 * - the plank with the title and "N / M", and under it a gauge of the whole (gold, with a moving glint);
 * - the trophy case: every achievement as a tile with its picture (runtime/ach_icons.c), a gold frame once unlocked,
 *   in grey with a padlock and a thin progress bar while locked; a gold cursor glides between the tiles (D-pad in
 *   four directions, held: repeat; L1 / R1 a page), the case scrolls smoothly when it does not fit;
 * - the plaque of the selected one: its picture at the art's own size in a gold (or stone) frame, light rays behind
 *   it once unlocked, the official name, "Unlocked" or "Locked", Limited Run's description (runtime/ach_desc.inc) and
 *   how far the game is (a bar with the count, or the event that tells of it and its state).
 * Animations (frame counted, no libm): the tiles pop in when the screen opens, the cursor glides and pulses, a glint
 * crosses the unlocked tiles in turn, the plaque's picture bounces in and its bar fills on every new selection, the
 * rays turn, sparkles twinkle.
 *
 * How: the screen is drawn every vblank while open (port_am_vblank, the game's thread, like the panel) in two layers:
 * the game-pixel canvas (the display's 240 / 256 rows, as wide as the picture's shape, the content at most 560 wide),
 * doubled, and over it at the doubled size the pictures, the cursor and the light effects, so a 64 px picture shows
 * the 128 px art pixel for pixel.  The presenters show it as an overlay over the whole picture (port_am_overlay:
 * runtime/sdl.c, shims/gpu_gl.c, the wasm2c host through port2/wasm), scaled up by whole multiples first.  Not on the
 * 3DS (its panel draws the shared canvas in a worker thread) nor on the JP build (no achievements there).
 *
 * Tests: --am-test FRAME[:SEL[:MASK]] opens it at FRAME with SEL selected and, with MASK (hex, bit i = achievement i),
 * those shown as unlocked (and a 4th field: the canvas width, for the wide shapes headless); --am-dump DIR writes
 * every drawn frame as DIR/am_FRAME.ppm (the doubled canvas). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port_runtime.h"
#include "panel_assets.h"

typedef unsigned u32;
extern int port_lang;
extern int port_frame, port_verbose;
extern int port_ach_count(void), port_ach_unlocked(int), port_ach_secret(int), port_ach_own(int), port_ach_icon(int, int *), port_ach_is_off(void);
extern const char *port_ach_name(int), *port_ach_desc(int);
extern void port_ach_progress(int i, int *cur, int *max, int *ev, int *st);
extern const char *port_panel_event_title(int e);
extern const unsigned char *port_ach_art(int i);   /* runtime/ach_icons.c: 128 x 128 RGBA */

static int open_, sel, dirty = 1, follow;
static int reveal;   /* Square on a locked one of the port's own: its description shown (until the selection moves) */
static unsigned short prev, swallow;
static int rep_btn, rep_t;
static int t_open, t_sel;        /* frames since the screen opened, since the selection changed */
static int cols = 5, vis_rows = 7;   /* the case's shape this time (for the pad) */

/* tests (--am-test / --am-dump) */
static int test_frame = -1, test_sel;
static unsigned long long test_mask;
static int test_masked, test_w;
static char dump_dir[256];
/* Opens the achievement menu at a frame, with chosen achievements unlocked (tests). */
int port_am_test(const char *spec) {
    char *e;
    test_frame = (int)strtol(spec, &e, 10);
    if (*e == ':') test_sel = (int)strtol(e + 1, &e, 10);
    if (*e == ':') test_mask = strtoull(e + 1, &e, 16), test_masked = 1;
    if (*e == ':') test_w = (int)strtol(e + 1, &e, 10);
    return test_frame >= 0;
}
/* Sets the folder where the menu's pictures are saved (tests). */
void port_am_dump_set(const char *dir) { snprintf(dump_dir, sizeof dump_dir, "%s", dir); }
/* Checks if an achievement is unlocked, or shown as unlocked in a test. */
static int unl(int i) { return test_masked ? i < 64 && (test_mask >> i & 1) : port_ach_unlocked(i); }
/* Gives the progress of an achievement. */
static void progress(int i, int *cur, int *max, int *ev, int *st) {
    port_ach_progress(i, cur, max, ev, st);
    if (test_masked && *max > 0 && unl(i)) *cur = *max;
    if (test_masked && *max > 0 && !unl(i)) *cur = (*max * ((i * 37) % 90 + 5) + 50) / 100;   /* (tests: made up) */
    if (test_masked && *ev >= 0 && !unl(i)) *st = i % 3 == 0;
}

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
/* Checks if the achievement menu can be opened. */
int port_am_entry(void) {
    static int known = -1;
    if (known < 0 && !port_ach_is_off()) known = available();
    return known > 0;
}
/* Checks if the achievement menu is open. */
int port_am_is_open(void) { return open_; }
/* Opens the achievement menu. */
void port_am_open(void) {
    if (!port_am_entry()) return;
    open_ = 1;
    dirty = 1;
    reveal = 0;
    follow = 2;          /* (the case scrolled to the selection at once, the cursor put there without gliding) */
    t_open = t_sel = 0;
    swallow = 0xffff;   /* the Cross that opened it, and whatever else is held, until let go */
    rep_btn = 0;
    if (port_verbose) port_printf("[ach-menu] open (frame %d)\n", port_frame);
}
/* Closes the achievement menu. */
static void close_(void) {
    open_ = 0;
    swallow = 0xffff;   /* the button that closed it does not reach the menu under it */
    if (port_verbose) port_printf("[ach-menu] closed (frame %d)\n", port_frame);
}
/* Moves the cursor over the achievements. */
static void move(int d) {
    int n = port_ach_count(), s = sel + d;
    if (d == 1 || d == -1) {   /* left / right: along the row, not round to the next one */
        if (s < 0 || s >= n || s / cols != sel / cols) return;
    } else {
        if (s < 0) s = d < -cols ? 0 : sel;   /* (up from the top row: stays; a page: to the first) */
        if (s > n - 1) s = sel / cols < (n - 1) / cols ? n - 1 : d > cols ? n - 1 : sel;
    }
    if (s != sel) {
        sel = s;
        reveal = 0;
        follow = 1;
        dirty = 1;
        t_sel = 0;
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
    /* the D-pad (held: again after 18 vblanks, then every 5), L1 / R1 a page */
    unsigned short h = b & ~swallow;
    int dir = (h & 0x10) ? -cols : (h & 0x40) ? cols : (h & 0x80) ? -1 : (h & 0x20) ? 1 : 0;
    if (press & 0xF0) {
        move(dir);
        rep_btn = dir;
        rep_t = 18;
    } else if (dir && dir == rep_btn) {
        if (--rep_t <= 0) {
            move(dir);
            rep_t = 5;
        }
    } else rep_btn = 0;
    if ((press & 0x8000) && port_ach_own(sel) && !unl(sel)) {   /* Square: its description shown, or hidden again */
        reveal ^= 1;
        dirty = 1;
    }
    if (press & 0x0400) move(-cols * (vis_rows > 1 ? vis_rows - 1 : 1));
    if (press & 0x0800) move(cols * (vis_rows > 1 ? vis_rows - 1 : 1));
}

/* ---------------------------------------------------------------- small maths (the port has no libm) */
static const short QSIN[65] = { 0, 6, 13, 19, 25, 31, 38, 44, 50, 56, 62, 68, 74, 80, 86, 92, 98, 104, 109, 115, 121,
                                126, 132, 137, 142, 147, 152, 157, 162, 167, 172, 177, 181, 185, 190, 194, 198, 202, 206,
                                209, 213, 216, 220, 223, 226, 229, 231, 234, 237, 239, 241, 243, 245, 247, 248, 250, 251,
                                252, 253, 254, 255, 255, 256, 256, 256 };
static int isin(int a) {   /* a: 256 a turn; -256..256 */
    a &= 255;
    return a < 64 ? QSIN[a] : a < 128 ? QSIN[128 - a] : a < 192 ? -QSIN[a - 128] : -QSIN[256 - a];
}
static int iatan2(int y, int x) {   /* 0..255 (256 a turn) */
    int ax = x < 0 ? -x : x, ay = y < 0 ? -y : y, a;
    if (!ax && !ay) return 0;
    if (ax >= ay) {
        int r = ay * 1024 / ax;   /* atan(r) ~ r pi/4 + 0.273 r (1 - r) */
        a = (32 * r + 11 * r * (1024 - r) / 1024) / 1024;
    } else {
        int r = ax * 1024 / ay;
        a = 64 - (32 * r + 11 * r * (1024 - r) / 1024) / 1024;
    }
    if (x < 0) a = 128 - a;
    if (y < 0) a = 256 - a;
    return a & 255;
}
/* an ease-out with a small overshoot, t of n: 0..1024 (about 1100 at the top) */
static int back_out(int t, int n) {
    if (t >= n) return 1024;
    if (t <= 0) return 0;
    int u = 1024 - t * 1024 / n;   /* 1 - t */
    /* 1 - u^3 + 0.6 * u^2 (1 - u) ... a gentle overshoot */
    return 1024 - u * u / 1024 * u / 1024 + 614 * (u * u / 1024) / 1024 * (1024 - u) / 1024;
}
static int ease_out(int t, int n) {   /* 0..1024 */
    if (t >= n) return 1024;
    if (t <= 0) return 0;
    int u = 1024 - t * 1024 / n;
    return 1024 - u * u / 1024 * u / 1024;
}

/* ---------------------------------------------------------------- colours and the sub-screen's pieces */
#define RGB(r, g, b) (0xFF000000u | (u32)(b) << 16 | (u32)(g) << 8 | (u32)(r))
static const u32 C_DARK = RGB(40, 24, 16), C_EDGE = RGB(170, 130, 110), C_WHITE = RGB(250, 246, 230),
                 C_WOODE = RGB(120, 70, 40), C_MUTED8 = RGB(110, 80, 66), C_RED8 = RGB(150, 30, 20),
                 C_YELLOW = RGB(255, 224, 96), C_GREEN8 = RGB(24, 110, 36), C_EDGE8 = RGB(236, 214, 196),
                 C_PINK = RGB(248, 200, 192), C_BROWN = RGB(96, 56, 30),
                 C_MAT = RGB(64, 40, 28);
#define SUB 64, 0
/* Draws the stone background of the game's menu. */
static void stone(int x, int y, int w, int h) { pa_tile(x, y, w, h, SUB, 152, 0, 80, 56, 288, 480); }
/* Draws a window of the game's menu. */
static void window_(int x, int y, int w, int h) { pa_nine(x, y, w, h, SUB, 0, 216, 248, 32, 8, 288, 487, 0); }
/* Draws a wooden plank of the game's menu. */
static void plank(int x, int y, int w) {
    pa_tile(x + 4, y, w - 8, 24, SUB, 193, 128, 31, 24, 288, 481);
    pa_spr(x, y, SUB, 184, 128, 4, 24, 288, 481, 0);
    pa_spr(x + w - 9, y, SUB, 224, 128, 9, 24, 288, 481, 0);
}
static u32 mixc(u32 a, u32 b, int k) {   /* a..b, k of 256 */
    int r = (int)(a & 255) + (((int)(b & 255) - (int)(a & 255)) * k >> 8),
        g = (int)(a >> 8 & 255) + (((int)(b >> 8 & 255) - (int)(a >> 8 & 255)) * k >> 8),
        bb = (int)(a >> 16 & 255) + (((int)(b >> 16 & 255) - (int)(a >> 16 & 255)) * k >> 8);
    return RGB(r, g, bb);
}

/* ---------------------------------------------------------------- the 8 px font, set tight
   (the game's 8 px glyphs sit in wide boxes: each one is drawn here from its first inked column, one pixel apart) */
static signed char g8_l[256], g8_w[256], g8_b[256];   /* first inked column, inked width, last inked row */
/* the letter under an accent (Latin-1 0xC0..0xFF): the 8 px font draws some accented ones a pixel low, so they are
   set on their base letter's foot */
static int base_of(int c) {
    static const char B[64 + 1] = "AAAAAAACEEEEIIII" "DNOOOOO.OUUUUY.s" "aaaaaaaceeeeiiii" "dnooooo.ouuuuy.y";
    return c >= 0xC0 && B[c - 0xC0] != '.' ? (unsigned char)B[c - 0xC0] : 0;
}
/* Measures the letters of the small font. */
static void g8_measure(void) {
    static int done;
    if (done) return;
    done = 1;
    static u32 buf[24 * 24];
    u32 *sv = pa_cv;
    int s[6] = { pa_cw, pa_ch, pa_clip_x0, pa_clip_y0, pa_clip_x1, pa_clip_y1 };
    pa_cv = buf, pa_cw = pa_ch = 24, pa_clip_x0 = pa_clip_y0 = 0, pa_clip_x1 = pa_clip_y1 = 24;
    for (int c = 33; c < 256; c++) {
        char one[2] = { (char)c, 0 };
        memset(buf, 0, sizeof buf);
        pa_text(4, 4, 8, one, C_DARK, C_DARK);
        int l = 99, r = -1, b = -1;
        for (int y = 0; y < 24; y++)
            for (int x = 0; x < 24; x++)
                if (buf[y * 24 + x] >> 24) {
                    if (x < l) l = x;
                    if (x > r) r = x;
                    b = y;
                }
        if (r < 0) g8_l[c] = 0, g8_w[c] = -1;
        else g8_l[c] = (signed char)(l - 4), g8_w[c] = (signed char)(r - l + 1);
        g8_b[c] = (signed char)b;
    }
    pa_cv = sv, pa_cw = s[0], pa_ch = s[1], pa_clip_x0 = s[2], pa_clip_y0 = s[3], pa_clip_x1 = s[4], pa_clip_y1 = s[5];
}
/* the signs the 8 px font lacks or sets badly, drawn: '%' (5 wide), ':' (1 wide), ',' (2 wide), in the glyphs'
   line (y + 1 .. y + 7) */
static int sign_w(int c) { return c == '%' ? 6 : c == ':' ? 2 : c == ',' ? 3 : 0; }   /* (the font's comma sits high) */
static void sign(int x, int y, int c, u32 body) {
    static const char *const PC[7] = { "##..#", "##.#.", "..#..", ".#...", "#..##", "...##", "....." };
    u32 ol = pa_outline;
    if (c == '%')
        for (int j = 0; j < 7; j++)
            for (int i = 0; i < 5; i++)
                if (PC[j][i] == '#') {
                    if (ol) for (int d = 0; d < 9; d++) if (d != 4) {
                        int xx = x + i + d % 3 - 1, yy = y + 1 + j + d / 3 - 1;
                        if (!(xx >= x && xx < x + 5 && yy >= y + 1 && yy < y + 8 && PC[yy - y - 1][xx - x] == '#'))
                            pa_put(xx, yy, ol);
                    }
                    pa_put(x + i, y + 1 + j, body);
                }
    if (c == ':') pa_put(x, y + 3, body), pa_put(x, y + 6, body);
    if (c == ',') pa_put(x + 1, y + 6, body), pa_put(x + 1, y + 7, body), pa_put(x, y + 8, body);
}
/* '¿' and '¡' where the 8 px font lacks them: the '?' and '!' turned half round */
static int turned(int c) { return (c == 0xBF || c == 0xA1) && g8_w[c] < 0 && g8_w[c == 0xBF ? '?' : '!'] > 0; }
/* Draws the Spanish opening marks, which are other letters turned round. */
static void turned_draw(int x, int y, int c, u32 body, u32 edge) {
    static u32 buf[24 * 24];
    char one[2] = { (char)(c == 0xBF ? '?' : '!'), 0 };
    u32 *sv = pa_cv, ol = pa_outline;
    int s6[6] = { pa_cw, pa_ch, pa_clip_x0, pa_clip_y0, pa_clip_x1, pa_clip_y1 };
    pa_cv = buf, pa_cw = pa_ch = 24, pa_clip_x0 = pa_clip_y0 = 0, pa_clip_x1 = pa_clip_y1 = 24, pa_outline = 0;
    memset(buf, 0, sizeof buf);
    pa_text(4, 4, 8, one, body, edge);
    pa_cv = sv, pa_cw = s6[0], pa_ch = s6[1], pa_clip_x0 = s6[2], pa_clip_y0 = s6[3], pa_clip_x1 = s6[4],
    pa_clip_y1 = s6[5], pa_outline = ol;
    int l = 99, r = -1, t = 99, b = -1;
    for (int j = 0; j < 24; j++)
        for (int i = 0; i < 24; i++)
            if (buf[j * 24 + i] >> 24) {
                if (i < l) l = i;
                if (i > r) r = i;
                if (j < t) t = j;
                if (j > b) b = j;
            }
    if (r < 0) return;
    for (int j = t; j <= b; j++)
        for (int i = l; i <= r; i++)
            if (buf[j * 24 + i] >> 24) {
                int X = x + (r - i), Y = y + (t - 4) + (b - j) + 1;   /* (a pixel lower: it hangs like the real one) */
                if (ol)
                    for (int d = 0; d < 9; d++)
                        if (d != 4) {
                            int ii = r - (X + d % 3 - 1 - x), jj = b - (Y + d / 3 - 1 - y - (t - 4) - 1);
                            if (ii < l || ii > r || jj < t || jj > b || !(buf[jj * 24 + ii] >> 24))
                                pa_put(X + d % 3 - 1, Y + d / 3 - 1, ol);
                        }
                pa_put(X, Y, buf[j * 24 + i]);
            }
}
/* Width of a text in the small font. */
static int t8_w(const char *s) {
    int w = 0;
    for (; *s; s++) {
        int c = (unsigned char)*s;
        if (turned(c)) c = c == 0xBF ? '?' : '!';
        w += sign_w(c) ? sign_w(c) + (pa_outline != 0) : c == ' ' || g8_w[c] < 0 ? 3 : g8_w[c] + 1 + (pa_outline != 0);
    }
    return w > 0 ? w - 1 - (pa_outline != 0) : 0;
}
/* Draws a text in the small font. */
static void t8(int x, int y, const char *s, u32 body, u32 edge) {
    for (; *s; s++) {
        int c = (unsigned char)*s;
        if (sign_w(c)) {
            sign(x, y, c, body);
            x += sign_w(c) + (pa_outline != 0);   /* (outlined: a pixel more between the letters) */
            continue;
        }
        if (turned(c)) {
            turned_draw(x, y, c, body, edge);
            x += g8_w[c == 0xBF ? '?' : '!'] + 1 + (pa_outline != 0);
            continue;
        }
        if (c == ' ' || g8_w[c] < 0) {
            x += 3;
            continue;
        }
        char one[2] = { (char)c, 0 };
        int bc = base_of(c), dy = bc && g8_w[bc] > 0 && g8_b[c] >= 0 ? g8_b[bc] - g8_b[c] : 0;
        pa_text(x - g8_l[c], y + dy, 8, one, body, edge);
        x += g8_w[c] + 1 + (pa_outline != 0);
    }
}

/* word wrap in w pixels (never cut: a word longer than the line is split); h 16: the game's 16 px font, h 8: the
   tight 8 px; centred in w when centre; draws when draw, returns the lines */
static int wrap(int x, int y, int h, int w, int lh, const char *s, u32 body, u32 edge, int draw, int centre) {
    char ln[200];
    int n = 0;
    while (*s) {
        while (*s == ' ') s++;
        if (!*s) break;
        int len = 0, brk = 0;
        for (int i = 0; s[i] && i < 199; i++) {
            memcpy(ln, s, i + 1);
            ln[i + 1] = 0;
            if ((h == 8 ? t8_w(ln) : pa_text_w(h, ln)) > w) break;
            len = i + 1;
            if (s[i + 1] == ' ' || !s[i + 1]) brk = len;
        }
        if (!len) len = 1;
        int take = brk && s[len] ? brk : len;
        memcpy(ln, s, take);
        ln[take] = 0;
        if (draw) {
            int lw = h == 8 ? t8_w(ln) : pa_text_w(h, ln), xx = centre ? x + (w - lw) / 2 : x;
            if (h == 8) t8(xx, y + n * lh, ln, body, edge);
            else pa_text(xx, y + n * lh, h, ln, body, edge);
        }
        s += take;
        n++;
    }
    return n ? n : 1;
}

/* ---------------------------------------------------------------- the doubled layer (pictures, cursor, light) */
static u32 *hv;                 /* 2W x 2H */
static int hw, hh, hx0, hy0, hx1, hy1;   /* its size, its clip */
static void h_blend(int x, int y, u32 c, int a) {   /* a 0..256 */
    if (x < hx0 || y < hy0 || x >= hx1 || y >= hy1 || a <= 0) return;
    u32 *p = &hv[y * hw + x];
    *p = a >= 256 ? c : mixc(*p, c, a);
}
static void h_add(int x, int y, int a) {   /* lighter by a (0..256) */
    if (x < hx0 || y < hy0 || x >= hx1 || y >= hy1 || a <= 0) return;
    u32 *p = &hv[y * hw + x], d = *p;
    int r = (int)(d & 255) + (a * 255 >> 8), g = (int)(d >> 8 & 255) + (a * 255 >> 8),
        b = (int)(d >> 16 & 255) + (a * 230 >> 8);
    *p = RGB(r > 255 ? 255 : r, g > 255 ? 255 : g, b > 255 ? 255 : b);
}
/* the picture of achievement i, side x side at (x, y) of the doubled layer: averaged from the 128 px art (cached for
   the sizes of the tiles and the plaque); grey while locked; NULL art: nothing */
static const u32 *art_scaled(int i, int side, int grey) {
    static u32 *cache[64][2][2];   /* [i][grey][the tiles' size, the plaque's] */
    static int cside[64][2][2];
    if (i < 0 || i >= 64 || side <= 0 || side > 128) return 0;
    int k = side > 64;   /* (tiles at most 52, the plaque at least 72) */
    if (cache[i][grey][k] && cside[i][grey][k] == side) return cache[i][grey][k];
    const unsigned char *a = port_ach_art(i);
    if (!a) return 0;
    u32 *o = cache[i][grey][k];
    if (o && cside[i][grey][k] < side) free(o), o = 0;
    if (!o && !(o = cache[i][grey][k] = malloc((size_t)side * side * 4))) return 0;
    cside[i][grey][k] = side;
    int secret = port_ach_secret(i), own = port_ach_own(i);
    for (int Y = 0; Y < side; Y++)
        for (int X = 0; X < side; X++) {
            int x0 = X * 128 / side, x1 = (X + 1) * 128 / side, y0 = Y * 128 / side, y1 = (Y + 1) * 128 / side;
            unsigned r = 0, g = 0, b = 0, n = 0;
            if (x1 <= x0) x1 = x0 + 1;
            if (y1 <= y0) y1 = y0 + 1;
            for (int v = y0; v < y1; v++)
                for (int u = x0; u < x1; u++) {
                    const unsigned char *p = a + ((size_t)v * 128 + u) * 4;
                    r += p[0], g += p[1], b += p[2], n++;
                }
            r /= n, g /= n, b /= n;
            if (grey && secret) {   /* a secret one: nearly black, only its outlines show (the user, 2026-12-17:
                                         black, not grey, so it is harder to guess) */
                unsigned l = (r * 77 + g * 150 + b * 29) >> 8;
                r = g = b = l / 7 + 4;
            } else if (grey && own) {   /* the port's own: darker still (the user, 2026-12-18), between the grey of
                                           Steam's and the black of the secret ones */
                unsigned l = (r * 77 + g * 150 + b * 29) >> 8;
                r = l * 2 / 5 + 10, g = l * 2 / 5 + 6, b = l * 2 / 5 + 2;
            } else if (grey) {   /* Steam's locked look: grey, a little darker, warmed towards the screen's browns */
                unsigned l = (r * 77 + g * 150 + b * 29) >> 8;
                r = l * 3 / 4 + 14, g = l * 3 / 4 + 8, b = l * 3 / 4 + 2;
            }
            o[Y * side + X] = RGB(r, g, b);
        }
    return o;
}
/* drawn at (x, y), shown at sz (<= side: shrunk round its centre for the pop-in, nearest from the cached size) */
static void art(int i, int x, int y, int side, int grey, int sz) {
    const u32 *p = art_scaled(i, side, grey);
    if (!p || sz <= 0) return;
    int o = (side - sz) / 2;
    for (int Y = 0; Y < sz; Y++)
        for (int X = 0; X < sz; X++) h_blend(x + o + X, y + o + Y, p[(Y * side / sz) * side + X * side / sz], 256);
}
/* a glint: a slanted band of light across the rect, at phase ph (0..256 crosses it) */
static void glint(int x, int y, int w, int h, int ph, int a) {
    int span = w + h, c = -h / 2 + (span + h) * ph / 256, bw = w / 5 + 2;
    for (int Y = 0; Y < h; Y++)
        for (int X = 0; X < w; X++) {
            int d = X + Y - c;
            if (d < 0) d = -d;
            if (d < bw) h_add(x + X, y + Y, a * (bw - d) / bw);
        }
}
/* a four-pointed sparkle of radius r (doubled pixels) */
static void sparkle(int x, int y, int r, int a) {
    if (r < 1 || a <= 0) return;
    for (int d = -r; d <= r; d++) {
        int k = a * (r + 1 - (d < 0 ? -d : d)) / (r + 1);
        h_add(x + d, y, k);
        if (d) h_add(x, y + d, k);
    }
    h_add(x - 1, y - 1, a / 3), h_add(x + 1, y - 1, a / 3), h_add(x - 1, y + 1, a / 3), h_add(x + 1, y + 1, a / 3);
}

/* ---------------------------------------------------------------- pixel art of the screen (game pixels) */
static void art_px2(int x, int y, const char *const *rows, int n, const u32 *pal);
static void padlock(int x, int y) {   /* 7 x 9, on the doubled layer */
    static const char *const P[9] = {
        ".00000.",
        "0122210",
        "020.020",
        "0000000",
        "0344430",
        "0340430",
        "0344430",
        "0333330",
        "0000000",
    };
    static const u32 pal[5] = { RGB(40, 24, 16), RGB(150, 150, 160), RGB(205, 205, 214), RGB(176, 120, 30),
                                RGB(240, 196, 70) };
    art_px2(x, y, P, 9, pal);
}
static void tick(int x, int y) {   /* 13 x 10, green with a dark rim, on the doubled layer */
    static const char *const T[10] = {
        "..........00",
        ".........0110",
        "........01120",
        "00.....01120.",
        "0120..01120..",
        "01120011220..",
        ".0112112200..",
        "..01122200...",
        "...012200....",
        "....0000.....",
    };
    static const u32 pal[3] = { RGB(30, 40, 20), RGB(120, 220, 90), RGB(50, 150, 50) };
    art_px2(x, y, T, 10, pal);
}
/* a bevelled frame t thick round (x, y, w, h): gold (kind 1) or wood (0), lit from the top left; dark rim outside */
static void bevel(int x, int y, int w, int h, int t, int kind) {
    static const u32 G[2][4] = { { RGB(112, 80, 60), RGB(178, 146, 118), RGB(146, 112, 88), RGB(96, 66, 48) },
                                 { RGB(140, 84, 10), RGB(255, 236, 140), RGB(236, 184, 48), RGB(176, 110, 16) } };
    const u32 *g = G[kind];
    pa_fill(x - t - 1, y - t - 1, w + 2 * t + 2, 1, C_DARK);
    pa_fill(x - t - 1, y + h + t, w + 2 * t + 2, 1, C_DARK);
    pa_fill(x - t - 1, y - t, 1, h + 2 * t, C_DARK);
    pa_fill(x + w + t, y - t, 1, h + 2 * t, C_DARK);
    for (int k = 0; k < t; k++) {
        u32 lt = k == 0 ? g[1] : g[2], dk = k == 0 ? g[3] : g[0];
        int X = x - t + k, Y = y - t + k, W = w + 2 * (t - k), H = h + 2 * (t - k);
        pa_fill(X, Y, W, 1, lt);
        pa_fill(X, Y, 1, H, lt);
        pa_fill(X, Y + H - 1, W, 1, dk);
        pa_fill(X + W - 1, Y + 1, 1, H - 1, dk);
    }
}
/* a gauge: dark rim, the empty part recessed, the filled part in gold (f of 1024) */
static void gauge(int x, int y, int w, int h, int f) {
    pa_fill(x, y, w, h, C_DARK);
    pa_fill(x + 1, y + 1, w - 2, h - 2, RGB(92, 70, 64));
    pa_fill(x + 1, y + 1, w - 2, 1, RGB(64, 46, 42));
    int fw = (w - 2) * f / 1024;
    if (fw <= 0) return;
    for (int j = 1; j < h - 1; j++) {
        int k = (j - 1) * 256 / (h - 2 > 1 ? h - 3 : 1);
        u32 c = k < 96 ? mixc(RGB(255, 246, 170), RGB(250, 206, 64), k * 256 / 96)
                       : mixc(RGB(250, 206, 64), RGB(200, 120, 20), (k - 96) * 256 / 160);
        pa_fill(x + 1, y + j, fw, 1, c);
    }
    pa_fill(x + fw, y + 1, 1, h - 2, RGB(140, 80, 10));
}

/* game pixel art on the doubled layer */
static void art_px2(int x, int y, const char *const *rows, int n, const u32 *pal) {
    for (int j = 0; j < n; j++)
        for (int i = 0; rows[j][i]; i++)
            if (rows[j][i] != '.') {
                u32 c = pal[rows[j][i] - '0'];
                h_blend(2 * (x + i), 2 * (y + j), c, 256), h_blend(2 * (x + i) + 1, 2 * (y + j), c, 256);
                h_blend(2 * (x + i), 2 * (y + j) + 1, c, 256), h_blend(2 * (x + i) + 1, 2 * (y + j) + 1, c, 256);
            }
}

/* the event or item icon of achievement i centred at (cx, cy), game pixels (when its picture is not there) */
static void small_icon(int i, int cx, int cy, int flags) {
    int item, n = port_ach_icon(i, &item);
    if (n < 0) return;
    if (item) pa_item_icon(cx - 8, cy - 8, n, flags);
    else pa_event_icon(cx - pa_event_icon_w(n) / 2, cy - pa_event_icon_h(n) / 2, n, flags);
}

/* ---------------------------------------------------------------- the screen */
static int TILE = 20, PITCH = 29;   /* a tile's picture (game pixels; doubled on the other layer); with its 2 px frame
                                      and rim TILE + 6, and 3 px apart: PITCH */
static u32 *cv;          /* the game-pixel canvas */
static int cw, ch;       /* its size this time */
static volatile int want_w = 320;   /* the canvas width for the picture's shape (set by port_am_overlay) */
static int t_now, scroll16 = -1, cur16x = -1, cur16y;
static int lay_w, lay_h, big = 64;   /* the plaque's picture side, for the tallest plaque at this size */

/* a row's state for the plaque (Latin-1) */
static void state_line(int i, char *b, int n, int *col) {
    snprintf(b, n, "%s", unl(i) ? T_GOT[L()] : T_LOCKED[L()]);
    *col = unl(i);
}
/* the plaque's texts of achievement i in width w: name, description, the event's line; returns its height for a
   picture of side bs (draws nothing) */
static int plaque_h(int i, int w, int bs) {
    char nm[200], desc[300], evl[200];
    int cur, max, ev, st, foot = 8;
    latin1(port_ach_name(i), nm, sizeof nm);
    latin1(port_ach_desc(i), desc, sizeof desc);
    progress(i, &cur, &max, &ev, &st);
    if (max > 0) foot = 20;   /* (the bar: as drawn by render) */
    else if (ev >= 0) {       /* (the event's lines with the rule above them) */
        const char *t = port_panel_event_title(ev);
        snprintf(evl, sizeof evl, "%s: %s", T_EVENT[L()], t ? t : "?");
        foot = wrap(0, 0, 8, w, 10, evl, 0, 0, 0, 1) * 10 + 24;
    }
    return 14 + bs + 6 + 5 + wrap(0, 0, 16, w, 16, nm, 0, 0, 0, 1) * 16 + 2 + 12 + 4 +
           wrap(0, 0, 8, w, 10, desc, 0, 0, 0, 1) * 10 + 6 + foot;
}

/* Draws the achievement menu. */
static void render(void) {
    int W = cw, H = ch, N = port_ach_count(), got = 0;
    char b[400], nm[200];
    g8_measure();
    for (int i = 0; i < N; i++) got += unl(i);

    /* the layout: the content at most 560 wide in the middle; the case on the left, the plaque on the right */
    int CW = (W < 568 ? W : 568) - 8, X0 = (W - CW) / 2, top = 42, bot = H - 4;
    int pw = CW * 46 / 100;   /* the plaque about half, at least 180 (4 columns at 4:3), at most 250 */
    if (pw < 180) pw = 180;
    if (pw > 250) pw = 250;
    for (TILE = 32; TILE > 20; TILE -= 4) {   /* the biggest tiles with which the whole case fits */
        PITCH = TILE + 9;
        cols = (CW - pw - 4 - 12 + 3) / PITCH;
        if (cols > 0 && ((N + cols - 1) / cols) * PITCH - 3 <= bot - top - 12) break;
    }
    PITCH = TILE + 9;
    cols = (CW - pw - 4 - 12 + 3) / PITCH;
    if (cols < 1) cols = 1;
    int gwid = cols * PITCH - (PITCH - (TILE + 6)) + 12;
    pw = CW - gwid - 4;
    if (pw > 250) {   /* (wide pictures: the rest shared out on both sides) */
        X0 += (pw - 250) / 2;
        pw = 250;
    }
    int gx_ = X0, gy_ = top, gh_ = bot - top, px_ = X0 + gwid + 4;
    /* the frame: stone, the plank with the title and the count, the gauge of the whole under it, then the pink */
    stone(0, 0, W, H);
    {   /* the pink under the content (wide pictures: stone on both sides) */
        int a = gx_ - 4 < 0 ? 0 : gx_ - 4, e = px_ + pw + 4 > W ? W : px_ + pw + 4;
        if (a < 8) a = 0;
        if (W - e < 8) e = W;
        pa_fill(a, 38, e - a, H - 38, C_PINK);
        pa_fill(a, 38, e - a, 1, RGB(150, 110, 96));
        if (a) pa_fill(a, 38, 1, H - 38, RGB(150, 110, 96));
        if (e < W) pa_fill(e - 1, 38, 1, H - 38, RGB(150, 110, 96));
    }
    plank(0, 0, W);
    pa_spr(2, 0, SUB, 96, 48, 24, 24, 288, 481, 0);
    pa_spr(W - 26, 0, SUB, 96, 72, 24, 24, 288, 481, 0);
    pa_outline = C_DARK;
    pa_text(W / 2 - pa_text_w(16, T_TITLE[L()]) / 2, 4, 16, T_TITLE[L()], C_WHITE, C_WOODE);
    pa_outline = 0;
    int cx0 = gx_, cx1 = px_ + pw;   /* the content's edges */
    snprintf(b, sizeof b, T_COUNT[L()], got, N);
    pa_text_ol((W - cx1 < 30 ? W - 32 : cx1 - 6) - pa_text_w(16, b), 4, 16, b, C_YELLOW, C_WOODE, C_DARK);
    int pct = N ? got * 100 / N : 0;
    snprintf(b, sizeof b, "%d%%", pct);   /* (the 8 px font has no %: drawn by t8) */
    int gw = cx1 - cx0 - t8_w(b) - 6, gfill = (N ? got * 1024 / N : 0) * ease_out(t_open, 30) / 1024;
    gauge(cx0, 27, gw, 9, gfill);
    pa_outline = C_DARK;
    t8(cx1 - t8_w(b), 27, b, C_YELLOW, RGB(200, 150, 40));
    pa_outline = 0;
    window_(gx_, gy_, gwid, gh_);
    window_(px_, gy_, pw, gh_);

    /* the case */
    int rows = (N + cols - 1) / cols, vh = gh_ - 12, cont = rows * PITCH - 3;
    int gx = gx_ + (gwid - (cols * PITCH - 3)) / 2;
    vis_rows = (vh + 3) / PITCH;
    if (vis_rows < 1) vis_rows = 1;
    if (vis_rows > rows) vis_rows = rows;
    int viewh = vis_rows * PITCH - 3, vy = gy_ + 6 + (vh - viewh) / 2, first = 0;
    {   /* the scroll, by whole rows: the selected row in view, glided */
        static int first_;
        int r = sel / cols;
        if (follow == 2) first_ = r - vis_rows / 2;
        if (r < first_) first_ = r;
        if (r > first_ + vis_rows - 1) first_ = r - vis_rows + 1;
        if (first_ > rows - vis_rows) first_ = rows - vis_rows;
        if (first_ < 0) first_ = 0;
        first = first_;
        int want = first * PITCH;
        if (scroll16 < 0 || follow == 2) scroll16 = want * 16;
        else scroll16 += (want * 16 - scroll16) / 2 + (want * 16 > scroll16) - (want * 16 < scroll16);
    }
    int sc = scroll16 / 16;
    int c0 = pa_clip_x0, c1 = pa_clip_y0, c2 = pa_clip_x1, c3 = pa_clip_y1;
    pa_clip_x0 = gx_ + 3, pa_clip_y0 = vy, pa_clip_x1 = gx_ + gwid - 3, pa_clip_y1 = vy + viewh;
    for (int i = 0; i < N; i++) {
        int x = gx + i % cols * PITCH + 3, y = vy + i / cols * PITCH - sc + 3;
        if (y + TILE + 3 < vy || y - 3 > vy + viewh) continue;
        bevel(x, y, TILE, TILE, 2, unl(i));
        pa_fill(x, y, TILE, TILE, C_MAT);   /* (a margin round the picture, the user's request; under it while it pops in) */
        if (!port_ach_art(i)) {   /* (a picture not made yet: the event or item icon, as before the pictures) */
            pa_fill(x, y, TILE, TILE, RGB(236, 206, 188));
            {   /* (inside its frame: an event icon is wider than the tile) */
                int k0 = pa_clip_x0, k1 = pa_clip_y0, k2 = pa_clip_x1, k3 = pa_clip_y1;
                if (pa_clip_x0 < x) pa_clip_x0 = x;
                if (pa_clip_y0 < y) pa_clip_y0 = y;
                if (pa_clip_x1 > x + TILE) pa_clip_x1 = x + TILE;
                if (pa_clip_y1 > y + TILE) pa_clip_y1 = y + TILE;
                small_icon(i, x + TILE / 2, y + TILE / 2, unl(i) ? 0 : PA_SHADE);
                pa_clip_x0 = k0, pa_clip_y0 = k1, pa_clip_x1 = k2, pa_clip_y1 = k3;
            }
        }
    }
    pa_clip_x0 = c0, pa_clip_y0 = c1, pa_clip_x1 = c2, pa_clip_y1 = c3;
    (void)cont;
    /* the plaque's texts (game pixels); its picture, rays and bar fill come on the doubled layer below */
    int tx = px_ + 8, tw = pw - 16, cur, max, ev, st, u = unl(sel), col;
    if (lay_w != W || lay_h != H) {   /* the picture's side for the tallest plaque (the layout does not jump) */
        lay_w = W, lay_h = H;
        for (big = 64; big > 32; big -= 8) {
            int ok = 1;
            for (int i = 0; i < N && ok; i++) ok = plaque_h(i, tw, big) <= gh_;
            if (ok) break;
        }
    }
    progress(sel, &cur, &max, &ev, &st);
    int bx = px_ + (pw - big) / 2, by = gy_ + 14, y = by + big + 6 + 5;
    bevel(bx, by, big, big, 3, u);
    pa_fill(bx, by, big, big, C_MAT);   /* (a margin round the picture) */
    if (!port_ach_art(sel)) {   /* (its picture not made yet: the event or item icon, 3x) */
        int item, n = port_ach_icon(sel, &item), k = 3;
        pa_fill(bx, by, big, big, RGB(236, 206, 188));
        if (n >= 0 && !item) {   /* (3x, or smaller when that is wider than the picture's square) */
            int m = pa_event_icon_w(n) > pa_event_icon_h(n) ? pa_event_icon_w(n) : pa_event_icon_h(n);
            while (k > 1 && m * k > big - 8) k--;
        } else if (16 * k > big - 8)
            k = 2;
        int fl = (k == 3 ? PA_X3 : k == 2 ? PA_X2 : 0) | (u ? 0 : PA_SHADE);
        if (n >= 0 && item) pa_item_icon(bx + big / 2 - 8 * k, by + big / 2 - 8 * k, n, fl);
        else if (n >= 0)
            pa_event_icon(bx + big / 2 - pa_event_icon_w(n) * k / 2, by + big / 2 - pa_event_icon_h(n) * k / 2, n, fl);
    }
    latin1(port_ach_name(sel), nm, sizeof nm);
    y += wrap(tx, y, 16, tw, 16, nm, u ? C_BROWN : C_DARK, C_EDGE, 1, 1) * 16 + 2;
    state_line(sel, b, sizeof b, &col);
    int sw = t8_w(b) + (u ? 15 : 10);
    t8(tx + (tw - sw) / 2 + (u ? 15 : 10), y + 2, b, u ? C_GREEN8 : C_MUTED8, C_EDGE8);
    int mark_x = tx + (tw - sw) / 2, mark_y = y;
    y += 12 + 4;
    {
        char desc[300];
        latin1(port_ach_desc(sel), desc, sizeof desc);
        if (port_ach_own(sel) && !u && !reveal) snprintf(desc, sizeof desc, "???");   /* (Square shows it) */
        y += wrap(tx, y, 8, tw, 10, desc, C_DARK, C_EDGE8, 1, 1) * 10;
    }
    int bar_y = -1, bar_w = 0;
    if (max > 0) {   /* the bar at the plaque's foot, filled on the doubled layer */
        bar_w = tw;
        bar_y = gy_ + gh_ - 8 - 12;
    } else if (ev >= 0) {
        const char *t = port_panel_event_title(ev);
        snprintf(b, sizeof b, "%s: %s", T_EVENT[L()], t ? t : "?");
        int n = wrap(0, 0, 8, tw, 10, b, 0, 0, 0, 1), ey = gy_ + gh_ - 8 - n * 10 - 11;
        pa_fill(tx + 6, ey - 5, tw - 12, 1, RGB(226, 196, 176));
        wrap(tx, ey, 8, tw, 10, b, C_MUTED8, C_EDGE8, 1, 1);
        const char *s = T_ST[u ? 2 : st > 1 ? 1 : st][L()];
        t8(tx + (tw - t8_w(s)) / 2, ey + n * 10 + 1, s, u || st == 2 ? C_GREEN8 : st ? C_RED8 : C_MUTED8, C_EDGE8);
    }

    /* ---- the doubled layer */
    for (int Y = 0; Y < H; Y++) {
        const u32 *s = cv + Y * W;
        u32 *d = hv + 2 * Y * hw;
        for (int X = 0; X < W; X++) d[2 * X] = d[2 * X + 1] = s[X];
        memcpy(d + hw, d, (size_t)hw * 4);
    }
    hx0 = 0, hy0 = 0, hx1 = hw, hy1 = hh;
    /* the gauge's glint */
    if (gfill > 0) {
        int fw = (gw - 2) * gfill / 1024;
        hx0 = 2 * cx0 + 2, hx1 = 2 * cx0 + 2 + 2 * fw, hy0 = 56, hy1 = 70;
        glint(2 * cx0 - 40, 56, 2 * fw + 80, 14, (t_now * 2) % 512 < 256 ? (t_now * 2) % 512 : 999, 120);
        hx0 = 0, hx1 = hw, hy0 = 0, hy1 = hh;
    }
    /* the tiles' pictures (popping in when the screen opens), padlocks, small bars, glints */
    hx0 = 2 * (gx_ + 3), hy0 = 2 * vy, hx1 = 2 * (gx_ + gwid - 3), hy1 = 2 * (vy + viewh);
    for (int i = 0; i < N; i++) {
        int x = gx + i % cols * PITCH + 3, y2 = vy + i / cols * PITCH - sc + 3, ui = unl(i);
        if (y2 + TILE + 3 < vy || y2 - 3 > vy + viewh) continue;
        if (i == sel) continue;   /* (drawn lifted, below) */
        int delay = (i % cols + i / cols) * 2, sz = 2 * TILE * back_out(t_open - delay, 9) / 1024;
        if (sz > 2 * TILE) sz = 2 * TILE + (sz - 2 * TILE) / 2;
        art(i, 2 * x + 2, 2 * y2 + 2, 2 * TILE - 4, !ui, sz * (2 * TILE - 4) / (2 * TILE));
        if (sz < 2 * TILE - 2) continue;
        if (ui) {
            int ph = (t_now * 3 + i * 97) % 720;
            if (ph < 256) glint(2 * x, 2 * y2, 2 * TILE, 2 * TILE, ph, 170);
        } else {
            int c, m, e, s2;
            progress(i, &c, &m, &e, &s2);
            if (m > 0 && c > 0) {   /* a thin bar along the picture's foot */
                int bw2 = 2 * TILE - 4, f = bw2 * c / m;
                for (int k = 0; k < 4; k++)
                    for (int X = 0; X < bw2; X++)
                        h_blend(2 * x + 2 + X, 2 * y2 + 2 * TILE - 6 + k, k == 0 || k == 3 ? C_DARK :
                                X < f ? (k == 1 ? RGB(255, 236, 140) : RGB(236, 170, 40)) : RGB(90, 70, 60), 256);
            }
            padlock(x + TILE - 5, y2 - 2);
        }
    }
    hx0 = 2 * (gx_ + 3), hy0 = 2 * (gy_ + 3), hx1 = 2 * (gx_ + gwid - 3), hy1 = 2 * (gy_ + gh_ - 3);
    if (sc % PITCH) hy0 = 2 * vy - 8, hy1 = 2 * (vy + viewh) + 8;   /* (while the case glides: kept near the rows) */
    int lift = 2 * back_out(t_sel, 8) / 1024;   /* the selected picture lifted 4 doubled pixels out of its frame */
    {
        int i = sel, x = gx + i % cols * PITCH + 3, y2 = vy + i / cols * PITCH - sc + 3, ui = unl(i);
        int delay = (i % cols + i / cols) * 2, sz = (2 * TILE + 2 * lift) * back_out(t_open - delay, 9) / 1024;
        if (sz > 2 * TILE + 2 * lift) sz = 2 * TILE + 2 * lift;
        int X = 2 * x + 2 - lift, Y = 2 * y2 + 2 - lift, S = 2 * TILE - 4 + 2 * lift;
        if (sz >= S - 2 && port_ach_art(i)) {
            for (int k = 0; k < S; k++)   /* its shadow */
                for (int d = 1; d <= 3; d++)
                    h_blend(X + k + d, Y + S - 1 + d, C_DARK, 70), h_blend(X + S - 1 + d, Y + k + d, C_DARK, 70);
            const u32 *p = art_scaled(i, 2 * TILE - 4, !ui);
            if (p)
                for (int yy = 0; yy < S; yy++)
                    for (int xx = 0; xx < S; xx++) {
                        u32 c = p[(yy * (2 * TILE - 4) / S) * (2 * TILE - 4) + xx * (2 * TILE - 4) / S];
                        h_blend(X + xx, Y + yy, ui ? c : mixc(c, RGB(255, 240, 220), 40), 256);
                    }
            if (ui) {
                int ph = (t_now * 3) % 300;
                if (ph < 256) glint(X, Y, S, S, ph, 150);
            } else padlock(x + TILE - 5, y2 - 3);
        } else if (port_ach_art(i))
            art(i, 2 * x + 2, 2 * y2 + 2, 2 * TILE - 4, !ui, sz * (2 * TILE - 4) / (2 * TILE));
    }
    {   /* more rows above / below: small arrows, bobbing */
        static const char *const UP[4] = { "...0...", "..010..", ".01110.", "0000000" };
        static const char *const DN[4] = { "0000000", ".01110.", "..010..", "...0..." };
        static const u32 pal[2] = { RGB(120, 70, 20), RGB(255, 210, 60) };
        int bob = isin(t_now * 5) > 0, ax = gx_ + gwid / 2 - 3;
        if (first > 0) art_px2(ax, vy - 6 - bob, UP, 4, pal);
        if (first + vis_rows < rows) art_px2(ax, vy + viewh + 2 + bob, DN, 4, pal);
    }
    {   /* the cursor: a gold ring that glides from tile to tile and pulses */
        int x = gx + sel % cols * PITCH + 3, y2 = vy + sel / cols * PITCH - sc + 3;
        int tx16 = 2 * x * 16, ty16 = 2 * y2 * 16;
        if (cur16x < 0 || follow == 2) cur16x = tx16, cur16y = ty16;
        else {
            cur16x += (tx16 - cur16x) / 2 + (tx16 > cur16x) - (tx16 < cur16x);
            cur16y += (ty16 - cur16y) / 2 + (ty16 > cur16y) - (ty16 < cur16y);
        }
        int cx = cur16x / 16 - lift, cy = cur16y / 16 - lift, s = 2 * TILE + 2 * lift,
            pulse = 128 + isin(t_now * 4) / 2;   /* 0..256 */
        u32 ring = mixc(RGB(226, 120, 10), RGB(255, 214, 40), pulse);   /* (never pale: the case is cream) */
        for (int d = 12; d >= 1; d--) {   /* d 1..6 the ring (dark edges, a light line), 7..12 a glow outwards */
            int a = d <= 6 ? 256 : (13 - d) * 26 * (96 + pulse / 2) / 256;
            u32 c = d == 1 || d == 6 ? RGB(80, 36, 4) : d == 5 ? mixc(ring, RGB(255, 250, 200), 150) :
                    d <= 6 ? ring : RGB(250, 170, 30);
            int x0 = cx - d, y0 = cy - d, x1 = cx + s + d - 1, y1 = cy + s + d - 1;
            for (int X = x0 + 1; X < x1; X++) h_blend(X, y0, c, a), h_blend(X, y1, c, a);
            for (int Y = y0 + 1; Y < y1; Y++) h_blend(x0, Y, c, a), h_blend(x1, Y, c, a);
        }
        sparkle(cx - 4, cy - 4, 4 + (pulse >> 6), 230);
        sparkle(cx + s + 3, cy + s + 3, 4 + ((256 - pulse) >> 6), 230);
    }
    hx0 = 0, hy0 = 0, hx1 = hw, hy1 = hh;

    /* the plaque: rays behind the picture once unlocked, the picture bouncing in, the mark, the bar filling */
    hx0 = 2 * (px_ + 4), hy0 = 2 * (gy_ + 4), hx1 = 2 * (px_ + pw - 4), hy1 = 2 * (gy_ + gh_ - 4);
    int ccx = 2 * bx + big, ccy = 2 * by + big;
    if (u) {
        int R = 2 * big + 2 * 14, fade = ease_out(t_sel, 14), rot = t_now / 2;
        for (int Y = ccy - R; Y <= ccy + R; Y++)
            for (int X = ccx - R; X <= ccx + R; X++) {
                int dx = X - ccx, dy = Y - ccy, r2 = dx * dx + dy * dy;
                if (r2 > R * R) continue;
                int a = isin(iatan2(dy, dx) * 12 + rot);   /* 12 rays */
                if (a <= 0) continue;
                int fall = 256 - r2 * 256 / (R * R);
                h_blend(X, Y, RGB(255, 214, 90), a * fall / 256 * 110 / 256 * fade / 1024);
            }
    }
    {
        int sz = 2 * big * (717 + 307 * back_out(t_sel, 10) / 1024) / 1024;   /* 70 % -> a little over 100 % -> 100 % */
        hx0 = 2 * bx - 12, hy0 = 2 * by - 12, hx1 = 2 * (bx + big) + 12, hy1 = 2 * (by + big) + 12;
        sz = sz < 2 * big - 1 ? (sz < 2 ? 2 : sz) : 2 * big;
        art(sel, 2 * bx + 4, 2 * by + 4, 2 * big - 8, !u, sz * (2 * big - 8) / (2 * big));
        hx0 = 2 * bx, hy0 = 2 * by, hx1 = 2 * (bx + big), hy1 = 2 * (by + big);
        if (u) {
            int ph = (t_now * 3) % 600;
            if (ph < 256) glint(2 * bx, 2 * by, 2 * big, 2 * big, ph, 150);
        } else padlock(bx + big - 8, by + big - 10);
        hx0 = 2 * (px_ + 4), hy0 = 2 * (gy_ + 4), hx1 = 2 * (px_ + pw - 4), hy1 = 2 * (gy_ + gh_ - 4);
        if (u) {   /* sparkles on the frame */
            static const signed char sp[4][2] = { { -3, 10 }, { 100, -3 }, { 103, 70 }, { 30, 103 } };
            for (int k = 0; k < 4; k++) {
                int a = isin(t_now * 3 + k * 64);
                if (a > 0)
                    sparkle(2 * bx - 6 + sp[k][0] * (2 * big + 12) / 100, 2 * by - 6 + sp[k][1] * (2 * big + 12) / 100,
                            2 + a / 64, a);
            }
        }
    }
    if (u) tick(mark_x, mark_y);
    else padlock(mark_x, mark_y);
    if (bar_y >= 0) {   /* the count's bar */
        int f = max > 0 ? cur * 1024 / max : 0, shown = f * ease_out(t_sel, 18) / 1024;
        int c = max > 0 ? (cur * ease_out(t_sel, 18) + 512) / 1024 : 0;
        /* (drawn on the game-pixel grid but into the doubled layer, so it shows over what is there) */
        u32 *sv = pa_cv;
        int s6[6] = { pa_cw, pa_ch, pa_clip_x0, pa_clip_y0, pa_clip_x1, pa_clip_y1 };
        static u32 tmp[600 * 20];
        pa_cv = tmp, pa_cw = bar_w, pa_ch = 12, pa_clip_x0 = pa_clip_y0 = 0, pa_clip_x1 = bar_w, pa_clip_y1 = 12;
        memset(tmp, 0, sizeof tmp);
        gauge(0, 0, bar_w, 12, shown);
        snprintf(b, sizeof b, T_COUNT[L()], c, max);
        pa_outline = C_DARK;
        t8((bar_w - t8_w(b)) / 2, 2, b, C_WHITE, RGB(200, 190, 170));
        pa_outline = 0;
        pa_cv = sv, pa_cw = s6[0], pa_ch = s6[1], pa_clip_x0 = s6[2], pa_clip_y0 = s6[3], pa_clip_x1 = s6[4],
        pa_clip_y1 = s6[5];
        for (int Y = 0; Y < 12; Y++)
            for (int X = 0; X < bar_w; X++)
                if (tmp[Y * bar_w + X] >> 24) {
                    u32 c2 = tmp[Y * bar_w + X];
                    int xx = 2 * (tx + X), yy = 2 * (bar_y + Y);
                    h_blend(xx, yy, c2, 256), h_blend(xx + 1, yy, c2, 256), h_blend(xx, yy + 1, c2, 256),
                        h_blend(xx + 1, yy + 1, c2, 256);
                }
        if (u && shown >= 1024) {
            int ph = (t_now * 2) % 400;
            hx0 = 2 * tx + 2, hx1 = 2 * (tx + bar_w) - 2, hy0 = 2 * bar_y + 2, hy1 = 2 * (bar_y + 12) - 2;
            if (ph < 256) glint(2 * tx, 2 * bar_y, 2 * bar_w, 24, ph, 110);
        }
    }
    hx0 = 0, hy0 = 0, hx1 = hw, hy1 = hh;
    follow = 0;
}

/* ---------------------------------------------------------------- vblank (the game's thread) and the presenters */
static u32 *ready;           /* the finished doubled canvas */
static int ready_w, ready_h, ready_a = 255;
static volatile int seq, lock_;
/* Takes the lock of the picture. */
static void lk(void) { while (__sync_lock_test_and_set(&lock_, 1)); }
/* Lets go of the lock of the picture. */
static void ulk(void) { __sync_lock_release(&lock_); }
extern int port_gpu_display_h(void);

/* Saves the menu's picture to a file (tests). */
static void dump(void) {
    char p[300];
    snprintf(p, sizeof p, "%s/am_%06d.ppm", dump_dir, port_frame);
    FILE *f = fopen(p, "wb");
    if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", hw, hh);
    unsigned char *row = malloc((size_t)hw * 3);
    for (int y = 0; row && y < hh; y++) {
        for (int x = 0; x < hw; x++) {
            u32 c = hv[y * hw + x];
            row[x * 3] = c & 255, row[x * 3 + 1] = c >> 8 & 255, row[x * 3 + 2] = c >> 16 & 255;
        }
        fwrite(row, 3, hw, f);
    }
    free(row);
    fclose(f);
}

/* Work of the achievement menu on every frame: buttons, scroll and drawing. */
void port_am_vblank(void) {
    if (test_frame >= 0 && port_frame >= test_frame) {
        test_frame = -1;
        int n = port_ach_count();
        sel = test_sel < 0 ? 0 : test_sel >= n ? n - 1 : test_sel;
        port_am_open();
    }
    if (!open_) return;
    int H = port_gpu_display_h(), W = test_w ? test_w : want_w;
    if (H < 200 || H > 300) H = 240;
    if (W < 320) W = 320;
    if (W > 1024) W = 1024;
    /* (drawn every vblank while open: the screen is animated) */
    if (!cv && !(cv = malloc(1024 * 300 * 4))) return;
    if (!hv && !(hv = malloc(2048 * 600 * 4))) return;
    u32 *saved = pa_cv;
    int sv[6] = { pa_cw, pa_ch, pa_clip_x0, pa_clip_y0, pa_clip_x1, pa_clip_y1 };
    cw = W, ch = H, hw = 2 * W, hh = 2 * H;
    pa_cv = cv, pa_cw = W, pa_ch = H, pa_clip_x0 = pa_clip_y0 = 0, pa_clip_x1 = W, pa_clip_y1 = H;
    render();
    pa_cv = saved, pa_cw = sv[0], pa_ch = sv[1], pa_clip_x0 = sv[2], pa_clip_y0 = sv[3], pa_clip_x1 = sv[4],
    pa_clip_y1 = sv[5];
    if (dump_dir[0]) dump();
    t_open++, t_sel++, t_now++;
    dirty = 0;
    lk();
    if (!ready) ready = malloc(2048 * 600 * 4);
    if (ready) {
        memcpy(ready, hv, (size_t)hw * hh * 4);
        ready_w = hw, ready_h = hh;
        ready_a = t_open >= 6 ? 255 : t_open * 255 / 6;   /* (a quick fade in over the menu) */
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
        if (k > 4) k = 4;
        while (k > 1 && (size_t)ready_w * k * ready_h * k * 4 > 9u << 20) k--;   /* (at most 9 MB: every frame) */
        int nw = ready_w * k, nh = ready_h * k;
        if (nw != iw || nh != ih || !img) {
            free(img);
            img = malloc((size_t)nw * nh * 4);
            iw = nw, ih = nh;
        }
        u32 a = (u32)ready_a << 24;
        if (img)
            for (int yy = 0; yy < ready_h; yy++) {
                unsigned char *row = img + (size_t)yy * k * iw * 4;
                for (int xx = 0; xx < ready_w; xx++) {
                    u32 p = (ready[yy * ready_w + xx] & 0xFFFFFFu) | a;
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
