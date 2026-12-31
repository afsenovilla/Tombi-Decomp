/* --show-collision (port only, opt-in; docs/PORT.md "Collision view"): the collision data drawn over the game.
 *
 *  - the WHM boundaries of the depth plane Tomba stands in (docs/FORMATS.md "WHM"), read through the game's own
 *    getCollisionPlaneAt for every path position around him: floors green, ceilings blue, side walls red (pushing
 *    left) / magenta (pushing right), filled blocks yellow (outline), anything else grey;
 *  - the boxes of the live objects (box0..box3 at +0x6C, as boxesOverlapFlipAware reads them) and Tomba's: Tomba
 *    white, layer 2 (enemies, NPCs) red, layer 3 orange, layer 4 (mechanisms, platforms) cyan, layer 5 (items) yellow.
 *
 * The points are taken in the game loop (port_colview_tick, from port_debug_tick: the positions and the camera of the
 * frame that is being shown) and projected like the game projects its sprites (drawObjectSprite: the camera matrix
 * at 0x1F8000C0, then RTPS with the GTE's own screen distance and offset); port_colview_draw draws them in the vblank
 * with the debug overlay's fills.  With --fps every present draws them (shims/hfr.inc), moved back with the picture: each
 * point also keeps where it was on the previous tick's screen.  Nothing runs without the flag. */
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "port_runtime.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef short s16;
typedef int s32;
typedef long long s64;

int port_show_collision;

#define CV_VIEW_CAMERA 0xC0     /* scratchpad: MATRIX m[3][3] s16, t[3] s32 at +0x14 (the same in every release) */
#define CV_POOL_N 200
#define CV_POOL_SZ 0xD4

/* weak: a version whose port names it otherwise draws only the boxes */
extern char *getCollisionPlaneAt(short x, short y) __attribute__((weak));
extern int port_ws_whm_is_copy(const void *p);   /* ws_exits.c: a WHM column copied past an opened edge */
extern unsigned long port_gte_cfc2(int r);
extern int port_gpu_overlay_fill(int x, int y, int w, int h, u16 c);
extern void port_gpu_overlay_end(void);

/* a line on the screen and its colour; b: (where the ends were a tick before - where they are), x0 y0 x1 y1 */
typedef struct { s16 x0, y0, x1, y1; u16 c; s16 b[4]; } Seg;
/* the room exits (runtime/ws_exits.c: the position checks before each tryStartItemInteraction(o, 1, N) of the area
   code) */
#include "ws_exits.h"
typedef struct { s16 x, y, bx, by; u8 exit, cond; } Lab;          /* an exit's label: "EXIT n" ("?" with other conditions) */
static Lab labels[2][64];
static int label_count[2];
#define MAXSEG 4096
/* double buffer: the tick fills one while the vblank draws the other */
static Seg seg[2][MAXSEG];
static int seg_count[2], cur;
static volatile int ready = -1;

/* the camera of the frame (the matrix and translation at CV_VIEW_CAMERA) and the GTE's H, OFX, OFY */
typedef struct {
    s16 m[3][3];
    s32 t[3], h, ofx, ofy;
} Cam;
static Cam cam, cam_was;               /* this tick's and the previous one's */
static int was_ok;                     /* cam_was is the same room's previous tick */
static s32 back_h, back_y, back_d;     /* what add3 draws was this far away a tick before (the boxes; 0 the room) */

/* Reads the game's camera. */
static void cam_load(void) {
    const u8 *c = (const u8 *)PORT_SPAD(CV_VIEW_CAMERA);
    for (int i = 0; i < 9; i++) cam.m[i / 3][i % 3] = *(const s16 *)(c + 2 * i);
    for (int i = 0; i < 3; i++) cam.t[i] = *(const s32 *)(c + 0x14 + 4 * i);
    cam.ofx = (s32)port_gte_cfc2(24);
    cam.ofy = (s32)port_gte_cfc2(25);
    cam.h = (s32)(u16)port_gte_cfc2(26);
}
/* world (x, y, z) -> screen, as RTPS; 0 when behind the camera */
static int proj(const Cam *k, s32 x, s32 y, s32 z, int *sx, int *sy) {
    s64 vx = (((s64)k->t[0] << 12) + k->m[0][0] * (s64)x + k->m[0][1] * (s64)y + k->m[0][2] * (s64)z) >> 12;
    s64 vy = (((s64)k->t[1] << 12) + k->m[1][0] * (s64)x + k->m[1][1] * (s64)y + k->m[1][2] * (s64)z) >> 12;
    s64 vz = (((s64)k->t[2] << 12) + k->m[2][0] * (s64)x + k->m[2][1] * (s64)y + k->m[2][2] * (s64)z) >> 12;
    if (vz <= 0) return 0;
    *sx = (int)((k->ofx + (s64)k->h * vx * 65536 / vz) >> 16);
    *sy = (int)((k->ofy + (s64)k->h * vy * 65536 / vz) >> 16);
    return 1;
}
/* path position h, height y, depth d of an object whose path pointer is (or is not) its x */
static int proj_hd(const Cam *k, int hx, s32 h, s32 y, s32 d, int *sx, int *sy) {
    return hx ? proj(k, h, y, d, sx, sy) : proj(k, d, y, h, sx, sy);
}
/* (sx, sy) of the point a tick before, less where it is now; 0 without a previous tick or when it jumped */
static void proj_back(int hx, s32 h, s32 y, s32 d, int sx, int sy, s16 *b) {
    int x, z;
    b[0] = b[1] = 0;
    if (!was_ok || !proj_hd(&cam_was, hx, h + back_h, y + back_y, d + back_d, &x, &z)) return;
    x -= sx;
    z -= sy;
    if (x < -64 || x > 64 || z < -64 || z > 64) return;
    b[0] = (s16)x;
    b[1] = (s16)z;
}
/* appends a screen line to s (n lines so far), unless the list is full or the line is far off the screen */
static Seg *add(Seg *s, int *n, int x0, int y0, int x1, int y1, u16 c) {
    if (*n >= MAXSEG) return 0;
    if ((x0 < -400 && x1 < -400) || (x0 > 720 && x1 > 720) || (y0 < -256 && y1 < -256) || (y0 > 520 && y1 > 520))
        return 0;
    Seg *out = &s[(*n)++];
    out->x0 = (s16)x0;
    out->y0 = (s16)y0;
    out->x1 = (s16)x1;
    out->y1 = (s16)y1;
    out->c = c;
    return out;
}
/* a line between two path positions (h0, y0) and (h1, y1) at depth d, projected */
static Seg *add3(Seg *s, int *n, int hx, s32 h0, s32 y0, s32 h1, s32 y1, s32 d, u16 c) {
    int sx0, sy0, sx1, sy1;
    if (!proj_hd(&cam, hx, h0, y0, d, &sx0, &sy0) || !proj_hd(&cam, hx, h1, y1, d, &sx1, &sy1)) return 0;
    Seg *q = add(s, n, sx0, sy0, sx1, sy1, c);
    if (q) {
        proj_back(hx, h0, y0, d, sx0, sy0, q->b);
        proj_back(hx, h1, y1, d, sx1, sy1, q->b + 2);
    }
    return q;
}
/* the column x..x+1 of piece i of the WHM: flat ones that go on from the column before lengthen its line, so a floor
   is a few fills and not one per column (--fps draws them on every present) */
static struct { Seg *q; s32 x, y; } run[32];
/* Adds a line of the collision map to the list to draw. */
static void add_col(Seg *s, int *n, int hx, int i, s32 x, s32 y0, s32 y1, s32 d, u16 c) {
    int m = *n;
    Seg *q = add3(s, &m, hx, x, y0, x + 1, y1, d, c),
        *r = run[i].q;
    if (q && r && y0 == y1 && run[i].x == x && run[i].y == y0 && r->c == c && r->y0 == q->y1 && r->y1 == q->y1
        && r->x1 == q->x0) {
        r->x1 = q->x1;
        r->b[2] = q->b[2];
        r->b[3] = q->b[3];
        q = r;                                  /* (the new one's place is used again) */
    } else *n = m;
    run[i].q = y0 == y1 ? q : 0;
    run[i].x = x + 1;
    run[i].y = y0;
}

#define C_FLOOR 0x03E0
#define C_CEIL  0x7DE0
#define C_WALLL 0x001F
#define C_WALLR 0x7C1F
#define C_BLOCK 0x03FF
#define C_OTHER 0x4210

/* Whole part of a position. */
static s32 whole(const void *p) { return *(const s32 *)p >> 16; }

/* Checks if the player is in a room of the game. */
static int in_gameplay(void) {
    u8 *task = *(u8 **)PORT_SPAD(0x1D4);     /* the running task (debugmenu.c task_main) */
    return task && port_is_ram_ptr(task);
}

/* Collects the collision lines and boxes around the camera. */
void port_colview_tick(void) {
    if (!port_show_collision) return;
    int fill = cur ^ 1, n = 0;                 /* the buffer filled this frame */
    Seg *segs = seg[fill];
    u8 *pl = PORT_M0(PORT_A_PLAYER);
    s32 *path_h = *(s32 **)(pl + 0x40),
        *path_d = *(s32 **)(pl + 0x44);
    if (!in_gameplay() || !port_is_ram_ptr(path_h) || !port_is_ram_ptr(path_d)) {
        seg_count[fill] = label_count[fill] = 0;
        was_ok = 0;
        ready = fill;
        cur = fill;
        return;
    }
    static int was_room = -1, was_frame;
    static struct { u8 on; s32 h, y, d; } box_was[CV_POOL_N + 1];
    int room = *(u16 *)PORT_M0(PORT_A_GAME) << 16 | *(u16 *)PORT_M0(PORT_A_GAME + 2);
    cam_was = cam;
    cam_load();
    was_ok = room == was_room && port_frame - was_frame <= 8;
    was_room = room;
    was_frame = port_frame;
    back_h = back_y = back_d = 0;
    memset(run, 0, sizeof run);
    int hx = (u8 *)path_h == pl + 0x10;
    s32 H = *path_h >> 16, D = *path_d >> 16;
    /* the WHM boundaries of Tomba's plane, path column by path column */
    for (s32 x = H - 420; getCollisionPlaneAt && x <= H + 420; x++) {
        const u8 *col = (const u8 *)getCollisionPlaneAt((short)x, (short)D);
        /* (or the copy past an opened edge: ws_exits.c) */
        if (!col || (!port_is_ram_ptr((void *)col) && !port_ws_whm_is_copy(col))) continue;
        int piece_count = *(const u16 *)col;
        if (piece_count <= 0 || piece_count > 32) continue;
        for (int i = 0; i < piece_count; i++) {
            const u8 *piece = col + 2 + 8 * i;
            u16 attr = *(const u16 *)piece;
            s16 base_y = *(const s16 *)(piece + 2),
                dy = *(const s16 *)(piece + 4);
            int start = piece[6] & 15,
                width = piece[6] >> 4,
                cell_x = x & 7;
            /* a flat floor / ceiling covers the column (probeFloorPlaneAt) */
            if (dy && (attr & 3) && !(attr & 0x10) && (!width || cell_x < start || cell_x > start + width)) continue;
            int y0 = width ? base_y + dy * (cell_x - start) / width : base_y,
                y1 = width ? base_y + dy * (cell_x + 1 - start) / width : base_y + dy;
            if (attr & 0x10) {            /* filled block: its top edge (the surface) */
                add_col(segs, &n, hx, i, x, base_y, base_y, D, C_BLOCK);
            } else if (attr & 1) add_col(segs, &n, hx, i, x, y0, y1, D, C_FLOOR);
            else if (attr & 2) add_col(segs, &n, hx, i, x, y0, y1, D, C_CEIL);
            else if (attr & 4) {
                if (cell_x == start) add3(segs, &n, hx, x, base_y, x, base_y + dy, D, C_WALLL);
            }
            else if (attr & 8) {
                if (cell_x == start) add3(segs, &n, hx, x, base_y, x, base_y + dy, D, C_WALLR);
            }
            else if (width) add_col(segs, &n, hx, i, x, y0, y1, D, C_OTHER);
        }
    }
    /* the boxes: the live objects of the pool (layers 2-5), then Tomba */
    for (int k = 0; k <= CV_POOL_N; k++) {
        u8 *obj = k < CV_POOL_N ? PORT_M0(PORT_A_OBJECT_POOL + (u32)k * CV_POOL_SZ) : pl;
        int seen = box_was[k].on;
        box_was[k].on = 0;
        if (k < CV_POOL_N && (!obj[0] || obj[0x1C] < 2 || obj[0x1C] > 5)) continue;
        s16 b0 = *(s16 *)(obj + 0x6C),
            b1 = *(s16 *)(obj + 0x6E),
            b2 = *(s16 *)(obj + 0x70),
            b3 = *(s16 *)(obj + 0x72);
        s32 *obj_h = *(s32 **)(obj + 0x40),
            *obj_d = *(s32 **)(obj + 0x44);
        if (b1 <= 0 || b3 <= 0 || !port_is_ram_ptr(obj_h) || !port_is_ram_ptr(obj_d)) continue;
        u16 c = k == CV_POOL_N ? 0x7FFF
              : obj[0x1C] == 2 ? 0x001F : obj[0x1C] == 3 ? 0x021F : obj[0x1C] == 4 ? 0x7FE0 : 0x03FF;
        int obj_hx = (u8 *)obj_h == obj + 0x10;
        s32 h = *obj_h >> 16, y = whole(obj + 0x14), d = *obj_d >> 16;
        back_h = seen ? box_was[k].h - h : 0;
        back_y = seen ? box_was[k].y - y : 0;
        back_d = seen ? box_was[k].d - d : 0;
        box_was[k].on = 1;
        box_was[k].h = h;
        box_was[k].y = y;
        box_was[k].d = d;
        s32 left = (*(u16 *)(obj + 0x2E) & 1) ? b1 - b0 : b0;      /* (mirrored when flipped) */
        s32 x0 = h - left, x1 = x0 + b1, top = y - b2, bottom = top + b3;
        add3(segs, &n, obj_hx, x0, top, x1, top, d, c);
        add3(segs, &n, obj_hx, x0, bottom, x1, bottom, d, c);
        add3(segs, &n, obj_hx, x0, top, x0, bottom, d, c);
        add3(segs, &n, obj_hx, x1, top, x1, bottom, d, c);
    }
    back_h = back_y = back_d = 0;
    /* the exits of this room: their finite edges, at Tomba's depth (dim when his depth is outside the exit's) */
    {
        int area = *(u16 *)PORT_M0(PORT_A_GAME),
            sec = *(u16 *)PORT_M0(PORT_A_GAME + 2),
            count = 0;
        s32 Y = whole(pl + 0x14);
        for (int e = 0; e < port_exit_count; e++) {
            const Exit *x = &port_exits[e];
            if (x->area != area || sec > 31 || !(x->secs >> sec & 1)) continue;
            int far = D < x->d0 || D > x->d1;
            u16 c = x->cond ? (far ? 0x2129 : 0x4E7F) : (far ? 0x0110 : 0x023F);
            extern int port_ws_player_margin(void);   /* exits the port moves out (tools/colview_exits.py "ws") */
            s32 xh0 = x->h0 + x->ws0 * port_ws_player_margin(),
                xh1 = x->h1 + x->ws1 * port_ws_player_margin();
            s32 h0 = xh0 < H - 400 ? H - 400 : xh0,
                h1 = xh1 > H + 400 ? H + 400 : xh1;
            s32 y0 = x->y0 < Y - 320 ? Y - 320 : x->y0,
                y1 = x->y1 > Y + 240 ? Y + 240 : x->y1;
            if (h0 > h1 || y0 > y1) continue;
            if (xh0 == h0) add3(segs, &n, hx, h0, y0, h0, y1, D, c);
            if (xh1 == h1) add3(segs, &n, hx, h1 + 1, y0, h1 + 1, y1, D, c);
            if (x->y0 == y0) add3(segs, &n, hx, h0, y0, h1 + 1, y0, D, c);
            if (x->y1 == y1) add3(segs, &n, hx, h0, y1, h1 + 1, y1, D, c);
            int lx, ly;
            s32 lh = xh0 == h0 ? h0 + 2 : xh1 == h1 ? h1 - 40 : (h0 + h1) / 2,
                l_y = x->y0 == y0 ? y0 + 4 : y1 - 12;
            if (count < 64 && proj_hd(&cam, hx, lh, l_y, D, &lx, &ly)) {
                Lab *label = &labels[fill][count++];
                s16 b[2];
                proj_back(hx, lh, l_y, D, lx, ly, b);
                label->bx = b[0];
                label->by = b[1];
                label->x = (s16)lx;
                label->y = (s16)ly;
                label->exit = x->exit;
                label->cond = x->cond;
            }
        }
        label_count[fill] = count;
    }
    {   /* PORT_CVLOG=1: one line per game frame on stderr, "CVLOG area section H=.. Y=.. D=..", for
           tools/ws_exit_sweep.py */
        static int log_on = -1;
        if (log_on < 0) log_on = getenv("PORT_CVLOG") != NULL;
        if (log_on)
            fprintf(stderr, "CVLOG %d %d H=%d Y=%d D=%d\n", *(u16 *)PORT_M0(PORT_A_GAME),
                    *(u16 *)PORT_M0(PORT_A_GAME + 2), (int)H, (int)whole(pl + 0x14), (int)D);
    }
    seg_count[fill] = n;
    ready = fill;
    cur = fill;
}

/* every fill is clipped to the displayed picture: shims/gpu.c writes the overlay straight into VRAM, so a fill outside
   it would land in the texture pages */
extern int port_widescreen;
extern int port_gpu_overlay_rows(int *top);
static int disp_h = 240, disp_top;      /* (--zoom-out: rows above the game's y 0) */
static void put(int x, int y, int w, int h, u16 c) {
    int x0 = -port_widescreen, x1 = 320 + port_widescreen;
    y += disp_top;
    if (x < x0) {
        w -= x0 - x;
        x = x0;
    }
    if (x + w > x1) w = x1 - x;
    if (y < 0) {
        h += y;
        y = 0;
    }
    if (y + h > disp_h) h = disp_h - y;
    if (w > 0 && h > 0) port_gpu_overlay_fill(x, y, w, h, c);
}
/* a line of 1x1 fills (Bresenham); horizontal and vertical ones as one fill */
static void line(int x0, int y0, int x1, int y1, u16 c) {
    int dx = x1 > x0 ? x1 - x0 : x0 - x1,
        dy = y1 > y0 ? y1 - y0 : y0 - y1,
        sx = x0 < x1 ? 1 : -1,
        sy = y0 < y1 ? 1 : -1;
    if (dy == 0) {
        put(x0 < x1 ? x0 : x1, y0, dx + 1, 1, c);
        return;
    }
    if (dx == 0) {
        put(x0, y0 < y1 ? y0 : y1, 1, dy + 1, c);
        return;
    }
    int e = dx - dy, guard = 2048;
    while (guard--) {
        put(x0, y0, 1, 1, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * e;
        if (e2 > -dy) {
            e -= dy;
            x0 += sx;
        }
        if (e2 < dx) {
            e += dx;
            y0 += sy;
        }
    }
}

/* Moves a corner back by a part of a change, rounded. */
static int moved(int at, int b, float back) {
    float v = b * back;
    return at + (int)(v < 0 ? v - 0.5f : v + 0.5f);
}
/* shims/gpu.c draw_overlays, from the vblank or an --fps present; back: 0 = as the last tick found it .. 1 = as the
   tick before did (an interpolated present shows a picture in between) */
void port_colview_draw(float back) {
    int shown = ready;                         /* the buffer the last tick finished */
    if (!port_show_collision || shown < 0) return;
    if (!port_gpu_overlay_fill(0, 0, 0, 0, 0)) return;
    disp_h = port_gpu_overlay_rows(&disp_top);
    for (int i = 0; i < seg_count[shown]; i++) {
        Seg *q = &seg[shown][i];
        line(moved(q->x0, q->b[0], back), moved(q->y0, q->b[1], back), moved(q->x1, q->b[2], back),
             moved(q->y1, q->b[3], back), q->c);
    }
    {
        extern void port_debug_text(int x, int y, const char *s, u16 col);
        char label_text[16];
        int xl = -port_widescreen, xr = 320 + port_widescreen - 48;
        for (int i = 0; i < label_count[shown]; i++) {
            Lab *q = &labels[shown][i];
            int x = moved(q->x, q->bx, back),
                y = moved(q->y, q->by, back) + disp_top;
            x = x < xl ? xl : x > xr ? xr : x;
            y = y < 0 ? 0 : y > disp_h - 8 ? disp_h - 8 : y;
            snprintf(label_text, sizeof label_text, q->cond ? "EXIT %d?" : "EXIT %d", q->exit);
            port_debug_text(x, y, label_text, q->cond ? 0x4E7F : 0x023F);
        }
    }
    port_gpu_overlay_end();
}
