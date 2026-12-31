/* The Check Tracker (Tomba! USA), from the Tomba! Recomp edition's tracker: every event and every item location
 * (chests; pickups, 1Ups and rewards), grouped by area, coloured by progress:
 *   grey   not found yet / not reachable yet
 *   white  found or reachable, but something it needs is missing
 *   yellow it can be done now
 *   green  done
 * The area Tomba is in is pink and opens by itself; the others show their header with done/total ("no access" when
 * none of it can be reached yet). The logic lives in tombi_ap.dll (tombi_tracker.cpp: the apworld's rules against
 * the game's memory); this file draws it in the game's own font, over the right side of the picture or in a window
 * of its own.
 *
 *   --check-tracker[=OPTIONS]  OPTIONS, comma separated: show (shown at start), events, chests, items (none of the
 *                              three: all), hidedone, hideunfound, here (only the area Tomba is in), noaccess (mark
 *                              the areas that can't be reached yet), window (its own window), size=1|2|3 (big ..
 *                              small text)
 * Mouse: a click on an area opens or closes it, a click on a row shows what it needs (again: hides it), the wheel
 * scrolls, and the words at the bottom do what their keys do.
 * Over the picture its title drags it about, and its edges and corners resize it; its own window does both as any
 * window. The places and sizes are kept in tomba_tracker.ini in the game folder.
 * Keys: F2 show / hide; with it shown: Page Up / Page Down move the selection, Home goes back to the area Tomba is
 * in, F3 shows what the selected row needs, F4 cycles all / hide done / only this area.
 * Without --check-tracker nothing here runs. */
#if defined(__wasm__) || defined(__3DS__)   /* Android / Switch / 3DS: no randomizer library, no tracker */
void port_tracker_options(const char *o) { (void)o; }
/* Not in this build. */
void port_tracker_vblank(void) {}
/* Not in this build. */
void port_tracker_placed(int x, int y, int w, int h) { (void)x, (void)y, (void)w, (void)h; }
/* Not in this build. */
const unsigned char *port_tracker_overlay(int pic_w, int pic_h, int *w, int *h, int *changed, int *x, int *y, int *dw, int *dh)
{
    (void)pic_w, (void)pic_h, (void)w, (void)h, (void)changed, (void)x, (void)y, (void)dw, (void)dh;
    return 0;
}
#ifdef __3DS__   /* runtime/sdl.c's calls (the wasm2c build has them in wasm/host_sdl.c) */
int port_tracker_key(int sc, int rep) { (void)sc, (void)rep; return 0; }
/* Not in this build. */
int port_tracker_wheel(int y) { (void)y; return 0; }
/* Not in this build. */
int port_tracker_click(unsigned id, int main, int x, int y) { (void)id, (void)main, (void)x, (void)y; return 0; }
/* Not in this build. */
int port_tracker_drag(int x, int y, int held) { (void)x, (void)y, (void)held; return 0; }
/* Not in this build. */
int port_tracker_window_closed(unsigned id) { (void)id; return 0; }
#endif
#else
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <SDL2/SDL.h>
#include "fuzzy_shim.h"
#include "panel_assets.h"
#include "../ap/src/tombi_ap.h"

extern const tombi_ap_api *port_ap_api(void);

static int on;                   /* --check-tracker */
static int show_details, test_move;
static volatile int visible;
static unsigned flags = TT_EVENTS | TT_CHESTS | TT_ITEMS | TT_NO_ACCESS;
static int size_opt = 2;         /* 1 big, 2 medium, 3 small text */
static int want_window;          /* in its own window */

static void size_load(void);
/* Reads the options of the tracker. */
void port_tracker_options(const char *o)
{
    unsigned kinds = 0;
    on = 1;
    size_load();
    flags = TT_NO_ACCESS;
    for (const char *p = o; p && *p;) {
        const char *e = strchr(p, ',');
        size_t n = e ? (size_t)(e - p) : strlen(p);
#define IS(w) (n == sizeof(w) - 1 && !strncmp(p, w, n))
        if (IS("show")) visible = 1;
        else if (IS("events")) kinds |= TT_EVENTS;
        else if (IS("chests")) kinds |= TT_CHESTS;
        else if (IS("items")) kinds |= TT_ITEMS;
        else if (IS("hidedone")) flags |= TT_HIDE_DONE;
        else if (IS("hideunfound")) flags |= TT_HIDE_UNFOUND;
        else if (IS("here")) flags |= TT_ONLY_HERE;
        else if (IS("access")) flags |= TT_NO_ACCESS;
        else if (IS("noaccess")) flags |= TT_NO_ACCESS;
        else if (IS("nomark")) flags &= ~TT_NO_ACCESS;
        else if (IS("window")) want_window = 1;
        else if (IS("details")) show_details = 1;
        else if (n > 5 && !strncmp(p, "move=", 5)) test_move = atoi(p + 5);   /* tests: the selection moved once in game */
        else if (n == 6 && !strncmp(p, "size=", 5) && p[5] >= '1' && p[5] <= '3') size_opt = p[5] - '0';
#undef IS
        p = e ? e + 1 : 0;
    }
    flags |= kinds ? kinds : TT_EVENTS | TT_CHESTS | TT_ITEMS;
}

/* ---- input (the SDL event loop, runtime/sdl.c) ---- */
static volatile int in_move, in_home, in_details, in_filter, in_scroll, in_dirty;
static volatile int in_click, click_x, click_y;   /* a click, on the panel (its own pixels) */

/* Handles the tracker's keys. Returns 1 if the key was used. */
int port_tracker_key(int scancode, int repeat)
{
    if (!on) return 0;
    if (scancode == SDL_SCANCODE_F2) {
        if (!repeat) visible = !visible, in_dirty = 1;
        return 1;
    }
    if (!visible) return 0;
    switch (scancode) {
    case SDL_SCANCODE_PAGEUP: in_move--; break;
    case SDL_SCANCODE_PAGEDOWN: in_move++; break;
    case SDL_SCANCODE_HOME: in_home = 1; break;
    case SDL_SCANCODE_F3: if (!repeat) in_details = 1; break;
    case SDL_SCANCODE_F4: if (!repeat) in_filter = 1; break;
    default: return 0;
    }
    in_dirty = 1;
    return 1;
}

/* Scrolls the tracker with the wheel. */
int port_tracker_wheel(int y)
{
    if (!on || !visible) return 0;
    in_scroll -= 3 * y;
    in_dirty = 1;
    return 1;
}

/* where the presenter drew the panel (window pixels), and its size in its own pixels then */
static volatile int at_x, at_y, at_w, at_h, at_cw, at_ch;
/* Notes where the tracker is on the screen. */
void port_tracker_placed(int x, int y, int w, int h) { at_x = x, at_y = y, at_w = w, at_h = h; }

/* Notes a click on the tracker. */
static void click_at(int x, int y)
{
    click_x = x, click_y = y;
    in_click = 1;
    in_dirty = 1;
}

static int window_click(unsigned window_id, int x, int y);
static SDL_Window *twin;         /* its own window */

/* ---- its place and size: over the picture in 1/10000 of the picture (w, h 0: as size= has them; the right edge is
   what is kept, the panel being at the right of the picture at first), in its own window in window pixels */
#define ONE 10000
static volatile int fw, fh, fright = ONE, ftop, win_w, win_h, win_x, win_y, win_placed, size_dirty;
static volatile int pic_w_now, pic_h_now, off_x, off_y;   /* the picture's size, and the panel's place in it */
enum { E_LEFT = 1, E_BOTTOM = 2, E_RIGHT = 4, E_TOP = 8, E_MOVE = 16 };
static volatile int drag;
static int grab_x, grab_y, grab_l, grab_t, grab_r, grab_b;
static int hit_top;                                       /* the list's first row (render) */
#define SIZE_FILE "tomba_tracker.ini"
#define EDGE 5

/* Keeps a value inside its limits. */
static int in(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

/* Opens the file that keeps the tracker's size. */
static FILE *size_file(const char *mode)
{
    const char *d = getenv("TOMBI_DATA_DIR");   /* the launcher's: the game folder */
    char path[1024];
    snprintf(path, sizeof path, "%s%s" SIZE_FILE, d && *d ? d : "", d && *d ? "/" : "");
    return fopen(path, mode);
}

/* Reads the tracker's size. */
static void size_load(void)
{
    FILE *f = size_file("r");
    char ln[80];
    int v;
    if (!f) return;
    while (fgets(ln, sizeof ln, f)) {
        int a, b, c, d;
        if (sscanf(ln, "panel=%d %d %d %d", &a, &b, &c, &d) == 4) {
            fright = in(a, 1500, ONE), ftop = in(b, 0, 8000);
            fw = c ? in(c, 1500, ONE) : 0, fh = d ? in(d, 2000, ONE) : 0;
        } else if (sscanf(ln, "panel_width=%d", &v) == 1 && v) fw = in(v, 150, 1000) * 10;   /* (the first version's) */
        else if (sscanf(ln, "panel_height=%d", &v) == 1 && v) fh = in(v, 200, 1000) * 10;
        else if (sscanf(ln, "window_width=%d", &v) == 1 && v) win_w = in(v, 300, 4096);
        else if (sscanf(ln, "window_height=%d", &v) == 1 && v) win_h = in(v, 240, 4096);
        else if (sscanf(ln, "window_at=%d %d", &a, &b) == 2) win_x = a, win_y = b, win_placed = 1;
    }
    fclose(f);
}

/* Saves the tracker's size. */
static void size_save(void)
{
    FILE *f = size_file("w");
    if (!f) return;
    fprintf(f, "panel=%d %d %d %d\nwindow_width=%d\nwindow_height=%d\n", fright, ftop, fw, fh, win_w, win_h);
    if (win_placed) fprintf(f, "window_at=%d %d\n", win_x, win_y);
    fclose(f);
}

/* Which edge of the tracker is under the mouse. */
static int edge_at(int x, int y)
{
    if (!visible || want_window || at_w <= 0 || at_h <= 0 || at_ch <= 0) return 0;
    x -= at_x, y -= at_y;
    if (x < -EDGE || x > at_w + EDGE || y < -EDGE || y > at_h + EDGE) return 0;
    int e = (x <= EDGE ? E_LEFT : x >= at_w - EDGE ? E_RIGHT : 0) | (y <= EDGE ? E_TOP : y >= at_h - EDGE ? E_BOTTOM : 0);
    if (e & (E_LEFT | E_RIGHT)) e |= y <= 3 * EDGE ? E_TOP : y >= at_h - 3 * EDGE ? E_BOTTOM : 0;   /* (corners: easier) */
    if (e & (E_TOP | E_BOTTOM)) e |= x <= 3 * EDGE ? E_LEFT : x >= at_w - 3 * EDGE ? E_RIGHT : 0;
    if (!e && y < (hit_top - 2) * at_h / at_ch) e = E_MOVE;   /* the title */
    return e;
}

/* Changes the mouse pointer for an edge. */
static void cursor(int e)
{
    static SDL_Cursor *c[17];
    static int now;
    if (e == now) return;
    if (!c[e])
        c[e] = SDL_CreateSystemCursor(e == E_MOVE ? SDL_SYSTEM_CURSOR_SIZEALL
                                      : e == E_LEFT || e == E_RIGHT ? SDL_SYSTEM_CURSOR_SIZEWE
                                      : e == E_TOP || e == E_BOTTOM ? SDL_SYSTEM_CURSOR_SIZENS
                                      : e == (E_LEFT | E_BOTTOM) || e == (E_RIGHT | E_TOP) ? SDL_SYSTEM_CURSOR_SIZENESW
                                      : e ? SDL_SYSTEM_CURSOR_SIZENWSE : SDL_SYSTEM_CURSOR_ARROW);
    if (c[e]) SDL_SetCursor(c[e]);
    now = e;
}

/* Starts to pull an edge of the tracker. */
static int grab(int x, int y)
{
    int e = edge_at(x, y);
    if (!e) return 0;
    drag = e;
    grab_x = x, grab_y = y;
    grab_l = off_x, grab_t = off_y, grab_r = off_x + at_w, grab_b = off_y + at_h;
    return 1;
}

/* the mouse moved over the game's window (held: with the left button) or let the button go: 1 while the panel is
   dragged */
int port_tracker_drag(int x, int y, int held)
{
    if (!on) return 0;
    if (!drag) {
        cursor(edge_at(x, y));
        return 0;
    }
    int W = pic_w_now, H = pic_h_now, dx = x - grab_x, dy = y - grab_y;
    if (W > 0 && H > 0 && (dx || dy)) {
        int l = grab_l, t = grab_t, r = grab_r, b = grab_b, mw = W * 3 / 20, mh = H / 5;
        if (drag == E_MOVE) {
            dx = in(dx, -l, W - r > -l ? W - r : -l), dy = in(dy, -t, H - b > -t ? H - b : -t);
            fright = (r + dx) * ONE / W;
            ftop = (t + dy) * ONE / H;
        }
        if (drag & E_LEFT) l = in(l + dx, 0, r - mw);
        if (drag & E_RIGHT) r = in(r + dx, l + mw, W), fright = r * ONE / W;
        if (drag & E_TOP) t = in(t + dy, 0, b - mh), ftop = t * ONE / H;
        if (drag & E_BOTTOM) b = in(b + dy, t + mh, H);
        if (drag & (E_LEFT | E_RIGHT)) fw = (r - l) * ONE / W;
        if (drag & (E_TOP | E_BOTTOM)) fh = (b - t) * ONE / H;
        in_dirty = 1;
    }
    if (!held) {
        drag = 0;
        size_dirty = 1;
    }
    return 1;
}

/* a left click in a window (main: the game's): 1 when it was on the panel */
int port_tracker_click(unsigned window_id, int main, int x, int y)
{
    if (!on || !visible) return 0;
    if (!main) return window_click(window_id, x, y);
    if (want_window || at_w <= 0 || at_h <= 0 || at_cw <= 0) return 0;
    if (grab(x, y)) return 1;
    x -= at_x, y -= at_y;
    if (x < 0 || y < 0 || x >= at_w || y >= at_h) return 0;
    click_at(x * at_cw / at_w, y * at_ch / at_h);
    return 1;
}

/* ---- the list ---- */
#define FONT 8
#define LH 10
#define MAX_LINES 700
#define MAX_DETAIL 90
static tombi_tracker_line lines[MAX_LINES], detail[MAX_DETAIL];
static int n_lines, n_detail, done_all, total_all;
static int vis[MAX_LINES], n_vis;           /* the lines shown: headers, and the rows of the open areas */
static int32_t sel_id = -1;                 /* the selected line (its id; headers: area id | 0x40000000) */
static int follow = 1;                      /* the selection goes with Tomba's area */
static int filter_mode;                     /* F4: 0 as set, 1 hide done, 2 only this area */
static int here = 0xFF, last_here = -1;
static signed char pinned[256];             /* the areas clicked: 1 open, 2 closed, 0 as the selection has it */
static int first;                           /* the first line shown */
static int free_view;                       /* scrolled with the mouse: the view stays, wherever the selection is */
static int show_sel;                        /* once: the view moves so that the selection shows */

/* A number that names a line of the list. */
static int32_t line_key(const tombi_tracker_line *l) { return l->kind == TT_K_HEADER ? (l->id | 0x40000000) : l->id; }

/* Checks if an area is shown open. */
static int open_area(int area, int sel_area)
{
    int p = pinned[area & 255];
    return p ? p == 1 : area == here || area == sel_area;
}

/* Lists the lines that are shown. */
static void build_visible(void)
{
    int sel_area = -1;
    for (int i = 0; i < n_lines; i++)
        if (line_key(&lines[i]) == sel_id) { sel_area = lines[i].area; break; }
    n_vis = 0;
    for (int i = 0; i < n_lines; i++) {
        const tombi_tracker_line *l = &lines[i];
        if (l->kind == TT_K_HEADER || l->kind == TT_K_NOTE || open_area(l->area, sel_area)) vis[n_vis++] = i;
    }
}

/* Place of the chosen line in the list. */
static int sel_index(void)
{
    for (int i = 0; i < n_vis; i++)
        if (line_key(&lines[vis[i]]) == sel_id) return i;
    return -1;
}

/* Chooses the area where the player is. */
static void select_here(void)
{
    for (int i = 0; i < n_lines; i++)
        if (lines[i].kind == TT_K_HEADER && lines[i].area == here) {
            sel_id = line_key(&lines[i]);
            return;
        }
    sel_id = n_lines ? line_key(&lines[0]) : -1;
}

static void apply_input(void);

/* Asks for the list again with the current filters. */
static void refresh_list(const tombi_ap_api *api)
{
    unsigned f = flags;
    if (filter_mode == 1) f |= TT_HIDE_DONE;
    if (filter_mode == 2) f |= TT_ONLY_HERE;
    n_lines = api->tracker_list(f, lines, MAX_LINES, &done_all, &total_all);
    here = api->tracker_here();
    if (here != last_here) {    /* Tomba went somewhere else: his area again */
        last_here = here;
        follow = 1;
        free_view = 0;
        pinned[here & 255] = 0;
    }
    if (follow) select_here();
    build_visible();
    if (test_move && here != 0xFF) {
        in_move = test_move;
        test_move = 0;
        apply_input();
    }
    if (sel_index() < 0) {      /* the selected line went away (filtered, done ...) */
        select_here();
        build_visible();
    }
    n_detail = 0;
    if (show_details && sel_id >= 0 && !(sel_id & 0x40000000))
        n_detail = api->tracker_details(sel_id, detail, MAX_DETAIL);
}

/* what the panel showed where, when it was drawn last (render) */
#define MAX_HITS 64
static int32_t hit_key[MAX_HITS];
static int hit_n, hit_foot, hit_foot_x[4];

/* Does what a click on the tracker asks for. */
static void apply_click(int x, int y)
{
    if (y >= hit_foot) {
        if (x >= hit_foot_x[0] && x < hit_foot_x[1]) visible = 0;
        else if (x >= hit_foot_x[1] && x < hit_foot_x[2]) in_details = 1;
        else if (x >= hit_foot_x[2] && x < hit_foot_x[3]) in_filter = 1;
        return;
    }
    int row = y >= hit_top - 1 ? (y - hit_top + 1) / LH : -1;
    if (row < 0 || row >= hit_n) return;
    int32_t key = hit_key[row];
    int sel_area = -1;
    const tombi_tracker_line *l = 0;
    for (int i = 0; i < n_lines; i++) {
        if (line_key(&lines[i]) == sel_id) sel_area = lines[i].area;
        if (line_key(&lines[i]) == key) l = &lines[i];
    }
    if (!l || l->kind == TT_K_NOTE) return;
    follow = 0;
    free_view = 1;
    if (l->kind == TT_K_HEADER)
        pinned[l->area & 255] = open_area(l->area, sel_area) ? 2 : 1;
    else {
        show_details = !(show_details && key == sel_id);
        pinned[l->area & 255] = 1;
        show_sel = 1;
    }
    sel_id = key;
}

/* Handles the clicks, keys and scroll that are waiting. */
static void apply_input(void)
{
    if (in_click) {
        in_click = 0;
        apply_click(click_x, click_y);
    }
    if (in_scroll) {
        first += in_scroll;
        in_scroll = 0;
        free_view = 1;
    }
    if (in_filter) {
        in_filter = 0;
        filter_mode = (filter_mode + 1) % 3;
    }
    if (in_details) {
        in_details = 0;
        show_details = !show_details;
    }
    if (in_home) {
        in_home = 0;
        follow = 1;
        free_view = 0;
        pinned[here & 255] = 0;
        select_here();
    }
    int m = in_move;
    in_move = 0;
    if (m) follow = free_view = 0;
    /* one line at a time: entering an area opens it, so the lines shown change as the selection moves */
    for (; m && n_vis; m += m > 0 ? -1 : 1) {
        int i = sel_index() + (m > 0 ? 1 : -1);
        if (i < 0 || i >= n_vis) break;
        sel_id = line_key(&lines[vis[i]]);
        if (pinned[lines[vis[i]].area & 255] == 2) pinned[lines[vis[i]].area & 255] = 0;
        build_visible();
    }
}

/* ---- drawing (game pixels, 0xAABBGGRR) ---- */
#define RGBA(r, g, b, a) ((uint32_t)(r) | (uint32_t)(g) << 8 | (uint32_t)(b) << 16 | (uint32_t)(a) << 24)
static const uint32_t C_BG = RGBA(12, 14, 22, 205), C_SEL = RGBA(70, 80, 120, 230), C_EDGE = RGBA(0, 0, 0, 255),
                      C_RULE = RGBA(90, 100, 140, 255), C_MUTED = RGBA(150, 150, 165, 255);
static const uint32_t C_STATUS[] = {
    RGBA(110, 110, 118, 255),   /* not found / not reachable */
    RGBA(250, 250, 250, 255),   /* found / reachable */
    RGBA(255, 220, 64, 255),    /* can be done now */
    RGBA(90, 230, 100, 255),    /* done */
    RGBA(255, 140, 215, 255),   /* header: Tomba is here */
    RGBA(110, 110, 118, 255),   /* header: no access */
    RGBA(255, 220, 64, 255),    /* header: something can be done */
    RGBA(165, 190, 255, 255),   /* header */
    RGBA(90, 230, 100, 255),    /* met */
    RGBA(255, 100, 100, 255),   /* not met */
    RGBA(220, 220, 228, 255),   /* plain */
};

static uint32_t *cv;
static int cw, ch;

/* Draws a text that fits a width. */
static void text(int x, int y, int w, const char *s, uint32_t c)
{
    if (w <= 4) return;
    pa_text_fit(x, y, FONT, w, s, c, C_EDGE);
}

/* s word-wrapped into width w from (x, y): returns the lines used (draw 0: only counts) */
static int wrapped(int x, int y, int w, const char *s, uint32_t c, int draw, int max_lines)
{
    char ln[160];
    int n = 0;
    while (*s && n < max_lines) {
        int len = 0, last_space = -1;
        while (s[len] && len < (int)sizeof ln - 1) {
            ln[len] = s[len];
            ln[len + 1] = 0;
            if (pa_text_w(FONT, ln) > w) break;
            if (s[len] == ' ') last_space = len;
            len++;
        }
        if (s[len] && last_space > 0) len = last_space;
        if (len == 0) len = 1;
        memcpy(ln, s, (size_t)len);
        ln[len] = 0;
        if (draw) text(x, y + n * LH, w, ln, c);
        n++;
        s += len;
        while (*s == ' ') s++;
    }
    return n;
}

/* Draws the tracker. */
static void render(void)
{
    char buf[200];
    for (int i = 0; i < cw * ch; i++) cv[i] = C_BG;
    for (int y = 0; y < ch; y++) cv[y * cw] = cv[y * cw + cw - 1] = C_RULE;
    for (int x = 0; x < cw; x++) cv[x] = cv[(ch - 1) * cw + x] = C_RULE;
    static const char *fname[3] = { "", "  (hiding done)", "  (this area)" };
    snprintf(buf, sizeof buf, "Check Tracker  %d/%d%s", done_all, total_all, fname[filter_mode]);
    text(6, 4, cw - 12, buf, C_STATUS[7]);
    int top = 4 + LH + 3, bottom = ch - LH - 4;
    for (int x = 4; x < cw - 4; x++) cv[(top - 2) * cw + x] = C_RULE;
    static const char *foot[3] = { "F2 hide", "F3 info", "F4 filter" };
    for (int i = 0, x = 6; i < 3; i++) {
        hit_foot_x[i] = x;
        text(x, bottom + 1, cw - 6 - x, foot[i], C_MUTED);
        hit_foot_x[i + 1] = x += pa_text_w(FONT, foot[i]) + 10;
    }
    hit_foot = bottom - 2;
    hit_top = top;
    hit_n = 0;
    for (int x = 4; x < cw - 4; x++) cv[(bottom - 2) * cw + x] = C_RULE;
    /* the details take the lower part of the panel when shown */
    int list_bottom = bottom - 3;
    if (n_detail > 0) {
        int need = 0;
        for (int i = 0; i < n_detail; i++)
            need += wrapped(0, 0, cw - 20 - detail[i].indent * 8, detail[i].text, 0, 0, 6);
        int h = (need + 1) * LH;
        if (h > (bottom - top) * 55 / 100) h = (bottom - top) * 55 / 100;
        int dy = bottom - 3 - h;
        list_bottom = dy - 4;
        for (int x = 4; x < cw - 4; x++) cv[(dy - 2) * cw + x] = C_RULE;
        int y = dy + 2;
        for (int i = 0; i < n_detail && y + LH <= bottom - 3; i++) {
            const tombi_tracker_line *d = &detail[i];
            int x = 6 + d->indent * 8;
            uint32_t c = C_STATUS[d->status < 11 ? d->status : 10];
            if (d->kind == TT_K_HEADING) c = C_STATUS[7];
            if (d->kind == TT_K_LINE) {
                text(x, y, 8, d->status == TT_S_MET ? "+" : d->status == TT_S_UNMET ? "-" : "", c);
                x += 8;
            }
            int max = (bottom - 3 - y) / LH;
            y += LH * wrapped(x, y, cw - 6 - x, d->text, d->kind == TT_K_LINE ? C_STATUS[10] : c, 1, max < 6 ? max : 6);
        }
    }
    /* the list, scrolled so the selection shows (a few lines above it) */
    int rows = (list_bottom - top) / LH;
    if (rows < 1) return;
    int s = sel_index();
    if (free_view) {
        if (show_sel && s >= 0 && s < first) first = s;
        if (show_sel && s > first + rows - 1) first = s - rows + 1;
    } else if (s >= 0) {
        if (follow) first = s;
        if (s < first + 1) first = s - 1;
        if (s > first + rows - 3) first = s - rows + 3;
    }
    if (first > n_vis - rows) first = n_vis - rows;
    if (first < 0) first = 0;
    show_sel = 0;
    for (int r = 0; r < rows && first + r < n_vis; r++) {
        const tombi_tracker_line *l = &lines[vis[first + r]];
        int y = top + r * LH;
        if (r < MAX_HITS) hit_key[r] = line_key(l), hit_n = r + 1;
        if (first + r == s)
            for (int yy = y - 1; yy < y + LH - 1 && yy < ch; yy++)
                for (int x = 3; x < cw - 3; x++) cv[yy * cw + x] = C_SEL;
        int x = 6 + (l->kind == TT_K_HEADER || l->kind == TT_K_NOTE ? 0 : 8);
        uint32_t c = C_STATUS[l->status < 11 ? l->status : 10];
        const char *tab = strchr(l->text, '\t');
        if (tab) {   /* a header: the name, and its count at the right */
            int rw = pa_text_w(FONT, tab + 1);
            snprintf(buf, sizeof buf, "%.*s", (int)(tab - l->text), l->text);
            text(x, y, cw - 14 - x - rw, buf, c);
            text(cw - 6 - rw, y, rw + 1, tab + 1, c);
        } else if (l->kind == TT_K_CHEST) {
            snprintf(buf, sizeof buf, "Chest - %s", l->text);   /* (the game's font has no colon) */
            text(x, y, cw - 6 - x, buf, c);
        } else
            text(x, y, cw - 6 - x, l->text, c);
    }
}

/* ---- handing the frame to the presenter (spin lock: the presenters may run elsewhere) ---- */
static volatile int lock_;
/* Takes the lock of the picture. */
static void lk(void) { while (__sync_lock_test_and_set(&lock_, 1)); }
/* Lets go of the lock of the picture. */
static void ulk(void) { __sync_lock_release(&lock_); }
static uint32_t *ready;
static int ready_w, ready_h, ready_base, seq, shown;   /* base: the panel's pixels in the picture's height */
static int want_aspect_x1000 = 1333;

/* Height of the tracker for the chosen size. */
static int base_h(void) { return size_opt == 1 ? 270 : size_opt == 3 ? 480 : 360; }

/* Size of the tracker's picture. */
static void sizes(int *w, int *h)
{
    int H = base_h();
    if (want_window) H = size_opt == 1 ? 300 : size_opt == 3 ? 480 : 400;
    int W = want_window ? H * 55 / 100 : H * want_aspect_x1000 / 1000 * 47 / 100;
    if (W < 150) W = 150;
    if (W > 600) W = 600;
    if (want_window) {
        if (win_w) W = win_w / 2;
        if (win_h) H = win_h / 2;
    } else {
        if (fw) W = in(base_h() * want_aspect_x1000 / 1000 * fw / ONE, 80, 2000);
        if (fh) H = H * fh / ONE;
        if (H < 90) H = 90;
    }
    *w = W, *h = H;
}

/* Saves the tracker's picture to a file (tests). */
static void dump(void)
{
    const char *p = getenv("TOMBI_TRACKER_DUMP");   /* tests: the panel as a PPM over grey, every 60 vblanks */
    static int last = -1000;
    if (!p || !*p || port_frame - last < 60) return;
    last = port_frame;
    FILE *f = fopen(p, "wb");
    if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", cw, ch);
    for (int i = 0; i < cw * ch; i++) {
        uint32_t c = cv[i], a = c >> 24;
        unsigned char rgb[3];
        for (int k = 0; k < 3; k++) rgb[k] = (unsigned char)((((c >> (8 * k)) & 255) * a + 96 * (255 - a)) / 255);
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

static void window_vblank(void);

static void test_clicks(void)   /* tests: TOMBI_TRACKER_CLICK=frame:x:y,... clicks (more kinds below) */
{
    static const char *p;
    static int got;
    if (!got) got = 1, p = getenv("TOMBI_TRACKER_CLICK");
    int f, x, y;
    if (!p || sscanf(p, "%d:%d:%d", &f, &x, &y) != 3 || port_frame < f) return;
    SDL_Window *w = SDL_GetWindowFromID(want_window ? 2 : 1);
    SDL_Event e;
    memset(&e, 0, sizeof e);
    e.type = SDL_MOUSEBUTTONDOWN;
    e.button.button = SDL_BUTTON_LEFT;
    e.button.windowID = w ? SDL_GetWindowID(w) : 0;
    e.button.x = x, e.button.y = y;
    if (x <= -100) {   /* its own window resized: -x by y */
        if (twin) SDL_SetWindowSize(twin, -x, y), SDL_SetWindowPosition(twin, 140, 160);
        return (void)((p = strchr(p, ',')) && p++);
    }
    int kind = f % 10;   /* frames ending in 1: the mouse moves there with the button held, in 2: lets it go */
    if (kind == 1 || kind == 2) {
        memset(&e, 0, sizeof e);
        e.type = kind == 1 ? SDL_MOUSEMOTION : SDL_MOUSEBUTTONUP;
        if (kind == 1) e.motion.windowID = SDL_GetWindowID(w), e.motion.x = x, e.motion.y = y, e.motion.state = SDL_BUTTON_LMASK;
        else e.button.button = SDL_BUTTON_LEFT, e.button.windowID = SDL_GetWindowID(w), e.button.x = x, e.button.y = y;
    }
    if (x < 0) {   /* the wheel, y notches */
        memset(&e, 0, sizeof e);
        e.type = SDL_MOUSEWHEEL;
        e.wheel.y = y;
    }
    SDL_PushEvent(&e);
    port_printf("[tracker] test click %d,%d (panel at %d,%d %dx%d)\n", x, y, at_x, at_y, at_w, at_h);
    p = strchr(p, ',');
    if (p) p++;
}

/* Work of the tracker on every frame. */
void port_tracker_vblank(void)
{
    static int tick;
    if (!on) return;
    test_clicks();
    if (size_dirty) {
        size_dirty = 0;
        size_save();
    }
    const tombi_ap_api *api = port_ap_api();
    int vis_now = visible && api && api->version >= 2;
    if (!vis_now) {
        if (shown) {
            lk();
            shown = 0;
            seq++;
            ulk();
        }
        if (want_window) window_vblank();
        return;
    }
    int dirty = in_dirty;
    in_dirty = 0;
    if (++tick < 6 && !dirty && shown) {
        if (want_window) window_vblank();
        return;
    }
    tick = 0;
    pa_init();
    if (!pa_font_ok) return;
    apply_input();
    refresh_list(api);
    int W, H;
    sizes(&W, &H);
    if (!cv || W != cw || H != ch) {
        free(cv);
        cv = malloc((size_t)W * H * 4);
        if (!cv) return;
        cw = W, ch = H;
    }
    uint32_t *saved = pa_cv;
    int sv[6] = { pa_cw, pa_ch, pa_clip_x0, pa_clip_y0, pa_clip_x1, pa_clip_y1 };
    pa_cv = cv, pa_cw = cw, pa_ch = ch, pa_clip_x0 = pa_clip_y0 = 0, pa_clip_x1 = cw, pa_clip_y1 = ch;
    render();
    pa_cv = saved, pa_cw = sv[0], pa_ch = sv[1], pa_clip_x0 = sv[2], pa_clip_y0 = sv[3], pa_clip_x1 = sv[4],
    pa_clip_y1 = sv[5];
    dump();
    lk();
    free(ready);
    ready = malloc((size_t)cw * ch * 4);
    if (ready) {
        memcpy(ready, cv, (size_t)cw * ch * 4);
        ready_w = cw, ready_h = ch, ready_base = base_h();
        shown = 1;
    }
    seq++;
    ulk();
    if (want_window) window_vblank();
}

/* the presenters, once a presented frame: the panel as RGBA8 (w x h) to draw at (x, y) of the picture, dw x dh;
   NULL while it is hidden (or shown in its own window) */
const unsigned char *port_tracker_overlay(int pic_w, int pic_h, int *w, int *h, int *changed, int *x, int *y, int *dw,
                                          int *dh)
{
    static unsigned char *img;
    static int img_seq = -1, iw, ih, k, last_ph;
    *changed = 0;
    if (!on || want_window || pic_w <= 0 || pic_h <= 0) return 0;
    want_aspect_x1000 = pic_w * 1000 / pic_h;
    lk();
    if (!shown || !ready) {
        ulk();
        return 0;
    }
    if (img_seq != seq || last_ph != pic_h) {
        k = (pic_h + ready_base - 1) / ready_base;   /* whole multiples, then the presenter's own scale */
        if (k < 1) k = 1;
        if (k > 4) k = 4;
        int nw = ready_w * k, nh = ready_h * k;
        if (nw != iw || nh != ih || !img) {
            free(img);
            img = malloc((size_t)nw * nh * 4);
            iw = nw, ih = nh;
        }
        if (img)
            for (int yy = 0; yy < ready_h; yy++) {
                unsigned char *row = img + (size_t)yy * k * iw * 4;
                for (int xx = 0; xx < ready_w; xx++)
                    for (int i = 0; i < k; i++) memcpy(row + ((size_t)xx * k + i) * 4, &ready[yy * ready_w + xx], 4);
                for (int j = 1; j < k; j++) memcpy(row + (size_t)j * iw * 4, row, (size_t)iw * 4);
            }
        img_seq = seq;
        last_ph = pic_h;
        *changed = 1;
    }
    int rw = ready_w, rh = ready_h, rb = ready_base;
    at_cw = rw, at_ch = rh;
    ulk();
    if (!img) return 0;
    *w = iw, *h = ih;
    *dh = (int)((long long)rh * pic_h / rb);
    *dw = (int)((long long)rw * pic_h / rb);
    if (*dw > pic_w) *dw = pic_w;
    *x = in((int)((long long)fright * pic_w / ONE) - *dw, 0, pic_w - *dw);
    *y = in((int)((long long)ftop * pic_h / ONE), 0, pic_h > *dh ? pic_h - *dh : 0);
    pic_w_now = pic_w, pic_h_now = pic_h;
    off_x = *x, off_y = *y;
    return img;
}

/* ---- its own window (window option): the panel through the window surface, as the second screen does ---- */
static int twin_closed;

/* A click on the tracker's own window. */
static int window_click(unsigned window_id, int x, int y)
{
    if (!twin || window_id != SDL_GetWindowID(twin)) return 0;
    click_at(x / 2, y / 2);   /* (drawn at twice its size) */
    return 1;
}

/* Shows the tracker in its own window, on the main thread. */
static void window_frame_h(void *a)
{
    (void)a;
    if (!visible || twin_closed) {
        if (twin) SDL_HideWindow(twin);
        return;
    }
    lk();
    if (!shown || !ready) {
        ulk();
        return;
    }
    int w = ready_w * 2, h = ready_h * 2;
    if (!twin) {
        int x = SDL_WINDOWPOS_UNDEFINED, y = SDL_WINDOWPOS_UNDEFINED;
        if (win_placed) {   /* where it was left, if its title is still on a screen */
            SDL_Point at = { win_x + 100, win_y + 10 };
            SDL_Rect d;
            for (int i = 0; i < SDL_GetNumVideoDisplays(); i++)
                if (!SDL_GetDisplayBounds(i, &d) && SDL_PointInRect(&at, &d)) x = win_x, y = win_y;
        }
        twin = SDL_CreateWindow("Tomba! - Check Tracker", x, y, w, h,
                                SDL_WINDOW_RESIZABLE);
        if (!twin) {
            ulk();
            twin_closed = 1;
            port_printf("[tracker] window: %s\n", SDL_GetError());
            return;
        }
    }
    SDL_SetWindowMinimumSize(twin, 300, 240);
    SDL_ShowWindow(twin);
    SDL_Surface *sf = SDL_GetWindowSurface(twin);
    if (sf) SDL_FillRect(sf, 0, SDL_MapRGB(sf->format, 12, 14, 22));
    if (sf && !SDL_LockSurface(sf)) {
        static uint32_t *big;
        static int big_n;
        if (big_n < w * h) {
            free(big);
            big = malloc((size_t)w * h * 4);
            big_n = big ? w * h : 0;
        }
        if (big) {
            for (int yy = 0; yy < h; yy++)
                for (int xx = 0; xx < w; xx++) big[yy * w + xx] = ready[(yy / 2) * ready_w + xx / 2] | 0xFF000000u;
            SDL_ConvertPixels(w < sf->w ? w : sf->w, h < sf->h ? h : sf->h, SDL_PIXELFORMAT_ABGR8888, big, w * 4,
                              sf->format->format, sf->pixels, sf->pitch);
        }
        SDL_UnlockSurface(sf);
        SDL_UpdateWindowSurface(twin);
    }
    ulk();
}

/* Asks for the tracker's window to be drawn when it changes. */
static void window_vblank(void)
{
    static int last_seq = -1, last_visible = -1, still;
    if (!SDL_WasInit(SDL_INIT_VIDEO)) return;   /* (no video: headless runs) */
    if (twin && visible) {   /* resized by the player: the panel takes its size, kept once it has stood still */
        int w = 0, h = 0;
        SDL_GetWindowSize(twin, &w, &h);
        if (w > 0 && h > 0 && (w / 2 != ready_w || h / 2 != ready_h || (win_w && (w != win_w || h != win_h)))) {
            win_w = w, win_h = h;
            in_dirty = 1;
            still = 30;
        } else if (still && !--still)
            size_dirty = 1;
        int x = 0, y = 0;
        SDL_GetWindowPosition(twin, &x, &y);
        if (!(SDL_GetWindowFlags(twin) & SDL_WINDOW_MINIMIZED) && (x != win_x || y != win_y)) {
            win_x = x, win_y = y;
            win_placed = 1;
            still = 30;
        }
    }
    if (last_seq == seq && last_visible == visible) return;
    last_seq = seq, last_visible = visible;
    port_host_call(window_frame_h, 0);
}

/* the window's close button: hide it (F2 brings it back) */
int port_tracker_window_closed(unsigned window_id)
{
    if (!twin || window_id != SDL_GetWindowID(twin)) return 0;
    SDL_HideWindow(twin);
    visible = 0;
    return 1;
}
#endif /* __wasm__ || __3DS__ */
