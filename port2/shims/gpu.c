/* libgpu replacement and a software PS1 GPU (port milestone M2, step 1).
 *
 * DrawOTag walks the ordering table exactly like GPU DMA channel 2 in linked-list mode and feeds every packet
 * word to a GP0 command decoder.  The decoder rasterises into an emulated 1024x512 16-bit VRAM: flat/gouraud/
 * textured triangles and quads, rectangles and sprites, lines and polylines, fills and VRAM copies, with
 * 4/8/15-bit texture pages, CLUTs, texture windows, the four semi-transparency modes, texture modulation,
 * the drawing area and offset, and the mask bit.  The displayed frame is whatever the current DISPENV points at;
 * port_gpu_vblank() converts it to RGB, hands it to the SDL2 window (runtime/sdl.c) and, with --dump-frames,
 * writes it as PNG (a minimal stored-deflate writer below: no zlib dependency).  Carried over from port/shims/gpu.c
 * to the native-pointer port: the ordering-table links are native pointers below 16 MB (port_otaddr).
 *
 * The rasteriser is one of two backends (gpu_backend.h): the software one below (port_gpu_soft) and the OpenGL one
 * of gpu_gl.c (port_gpu_gl, the default with a window; --renderer soft|gl).  The decoder, VRAM, the libgpu API and
 * the frame dumps are shared; the host-side VRAM operations tell the backend what they wrote and what they read.
 *
 * Written for this project from the public GPU documentation (psx-spx); no emulator code is copied. */
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif
#include "port_runtime.h"
#include "../runtime/tomba3d.h"
#include "gpu_backend.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef short s16;
typedef int s32;
typedef unsigned int u32;
typedef struct { s16 x, y, w, h; } RECT;

extern const char *port_drawdump_path;
void port_drawdump(const u16 *vram, int tx, int ty, int depth, int cx, int cy, int tpage, int clut,
                   int u0, int v0, int w, int h, int sx, int sy, int sw, int sh, int semi, int kind);
/* --dump-textures / --texture-pack (texpack.c): only called while one is on */
extern int port_texpack_on;
void port_texpack_write(int x, int y, int w, int h, const u16 *src);
void port_texpack_copy(int sx, int sy, int dx, int dy, int w, int h);
const PortTexRep *port_texpack_prim(const GpuTex *t, const GpuVtx *v, int n);
const PortTexRep *port_texpack_box(const GpuTex *t, int u0, int v0, int u1, int v1);
extern int port_rewilded_on;            /* --rewilded-logo (runtime/rewilded.c): the title's logo at the internal resolution */
const PortTexRep *port_rewilded_rep(const GpuTex *t, int u, int v, int w, int h);

/* vram / wvram are pointers so that --fps (hfr.inc) can point them at a work copy while it replays a recorded frame */
static u16 vram_store[512][1024];
static u16 (*vram)[1024] = vram_store;
static int gpu_prims, gpu_lists;
/* How many drawing commands have been drawn. */
int port_gpu_packets(void) { return gpu_prims; }
unsigned port_ot_signature;          /* hash of the packets of the last DrawOTag (watchdog.c) */
int port_gpu_lists(void) { return gpu_lists; }
/* The port's VRAM. */
u16 *port_vram(void) { return &vram[0][0]; }

/* ------------------------------------------------------------------ backend selection */
const GpuBackend *port_gpu_be = &port_gpu_soft;
int port_renderer = -1;
static int gpu_started;
/* after the window exists (or in headless mode): --renderer gl (the default with a window) tries OpenGL and falls
   back to the software rasteriser when no context can be made; headless runs are software unless gl is asked for */
void port_gpu_start(void) {
    if (gpu_started) return;
    gpu_started = 1;
    int want_gl = port_renderer == 1 || (port_renderer < 0 && port_window);
    if (port_renderer == 2 && port_gpu_pica.start() == 0) port_gpu_be = &port_gpu_pica;
    else if (want_gl && port_gpu_gl.start() == 0) port_gpu_be = &port_gpu_gl;
    else {
        if (want_gl) port_printf("[gpu] OpenGL renderer unavailable: using the software rasteriser\n");
        port_gpu_be = &port_gpu_soft;
        port_gpu_soft.start();
    }
    port_printf("[gpu] renderer: %s\n", port_gpu_be->name);
}
/* runtime/ws_backdrop.c (how a stretched quad samples its texture) */
int port_gpu_is_gl(void) { return port_gpu_be == &port_gpu_gl; }
void port_hfr_report(void);
/* Stops the renderer and writes its final reports. */
void port_gpu_stop(void) {
    port_hfr_report();
    if (gpu_started && port_gpu_be->stop) port_gpu_be->stop();
}
#define be port_gpu_be

/* ------------------------------------------------------------------ GPU drawing state (GP0 E1..E6) */
GpuState port_gs = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 1023, 511, 0, 0, 0, 0 };
#define gs port_gs
/* texture page base in VRAM (x multiple of 64, y 0/256); depth 0 = 4-bit CLUT, 1 = 8-bit, 2 = 15-bit */
static struct { int tx, ty, tp; } tpg;

/* GPU command: texture page, transparency and dithering. */
static void set_drawmode(u32 w) {
    tpg.tx = (w & 15) * 64;
    tpg.ty = ((w >> 4) & 1) * 256;
    gs.abr = (w >> 5) & 3;
    tpg.tp = (w >> 7) & 3;
    if (tpg.tp == 3) tpg.tp = 2;
    gs.dither = (w >> 9) & 1;
    gs.dfe = (w >> 10) & 1;
}
/* Sets the texture page from a drawing command. */
static void set_texpage16(u32 t) { set_drawmode((gs.dither << 9) | (gs.dfe << 10) | (t & 0x1FF)); }

/* ================================================================== the software backend (port_gpu_soft) */
/* ------------------------------------------------------------------ pixel pipeline */
static inline u16 blend(u16 bg, u16 fg, int mode) {
    int br = bg & 31,
        bgc = (bg >> 5) & 31,
        bb = (bg >> 10) & 31;
    int fr = fg & 31,
        fgc = (fg >> 5) & 31,
        fb = (fg >> 10) & 31,
        r, g, b;
    switch (mode) {
    case 0:
        r = (br + fr) >> 1;
        g = (bgc + fgc) >> 1;
        b = (bb + fb) >> 1;
        break;
    case 1:
        r = br + fr;
        g = bgc + fgc;
        b = bb + fb;
        break;
    case 2:
        r = br - fr;
        g = bgc - fgc;
        b = bb - fb;
        break;
    default:
        r = br + (fr >> 2);
        g = bgc + (fgc >> 2);
        b = bb + (fb >> 2);
        break;
    }
    r = r < 0 ? 0 : r > 31 ? 31 : r;
    g = g < 0 ? 0 : g > 31 ? 31 : g;
    b = b < 0 ? 0 : b > 31 ? 31 : b;
    return (u16)(r | (g << 5) | (b << 10) | (fg & 0x8000));
}
/* write one pixel; semi = the primitive is semi-transparent (for textured pixels: only if texel bit 15) */
/* --widescreen (docs/PORT.md "Widescreen"): primitives drawn into a 320-wide display buffer go to wvram instead,
   a side plane where that buffer is ws_pad columns wider on each side (the drawing offset shifted by ws_pad), so
   whatever the game draws past the 4:3 edges is kept.  plot() writes through tgt/tgt_stride: vram when off. */
/* the game's screen-X culls widened by this (port_prelude.h PORT_WSX), = port_widescreen */
int port_ws_cull;

/* NOW LOADING's extra pig tiles (--widescreen: fixes.txt drawLoadingSprites).  The game's packet list for that screen is
 * 0x780 bytes a frame buffer with the sound driver's variables (BGM_SEQ_ID...) right behind it, sized for 7 columns
 * drawn twice in the screen's first frame: the wide columns written there ran over them, the area's song lost its
 * sequence number and was never closed.  They get their own packets: one slot a call, 4 calls (2 frames, 2 calls each).
 * Initialised, so it sits in .data, below 16 MB like every packet (port_prelude.h port_otaddr). */
#define LOADING_SIDE_COLS 16   /* a side: 768 px, wider than any aspect + zoom */
#define LOADING_SLOT_WORDS (2 * LOADING_SIDE_COLS * 6 * 5)   /* 6 rows of SPRT (5 words) */
static u32 loading_pool[4][LOADING_SLOT_WORDS] = {{1}};
static int loading_slot, loading_in_side;
static void *loading_side_next, *loading_game_next;

/* a call starts: the columns to draw on each side */
int port_loading_cols(void) {
    int n = (port_ws_cull + 47) / 48;
    loading_slot = (loading_slot + 1) & 3;
    loading_side_next = loading_pool[loading_slot];
    loading_in_side = 0;
    return n < 0 ? 0 : n > LOADING_SIDE_COLS ? LOADING_SIDE_COLS : n;
}

/* the packet pointer for the next tile: side = 1 a wide column, 0 the game's own (next: DEBUG_NEXT_PRIM now) */
void *port_loading_prim(void *next, int side) {
    if (side == loading_in_side) return next;
    loading_in_side = side;
    if (side) {
        loading_game_next = next;
        return loading_side_next;
    }
    loading_side_next = next;
    return loading_game_next;
}
/* research (docs/PORT.md "Pop-in check"), environment variables read at start-up with --widescreen:
 * PORT_WSXTRA=N   the culls keep N more columns each side (port_prelude.h PORT_WSX): a reference that draws more
 * PORT_PRIMLOG=F0:F1:FILE   every primitive of vblanks F0..F1: kind, tpage, CLUT, UV box, screen box (frame coords) */
int port_ws_xtra;
int port_primlog_on;
static FILE *primlog_f;
static int primlog_f0, primlog_f1,
           primlog_last = -1;
/* Debug aid: logs a drawing command that falls in the watched area. */
static void port_primlog(int tpage, int clut, int u0, int v0, int u1, int v1, int x0, int y0, int x1, int y1, int kind)
{
    if (port_frame < primlog_f0 || port_frame > primlog_f1) return;
    if (port_frame != primlog_last) {
        primlog_last = port_frame;
        fprintf(primlog_f, "F %d\n", port_frame);
    }
    fprintf(primlog_f, "%d %04x %04x %d %d %d %d %d %d %d %d\n", kind, tpage & 0xffff, clut & 0xffff, u0, v0, u1, v1,
            x0, y0, x1, y1);
}
/* Reads the area to watch from the PORT_PRIMLOG environment variable. */
void port_primlog_init(void)
{
    const char *e = getenv("PORT_PRIMLOG");
    char path[400];
    if (e && sscanf(e, "%d:%d:%399s", &primlog_f0, &primlog_f1, path) == 3 && (primlog_f = fopen(path, "w")))
        port_primlog_on = 1;
}
/* extra columns on each side of a 320-wide frame; 0 = off (53 = 16:9, 120 = 21:9, 267 = 32:9) */
int port_widescreen;
#define WS_STRIDE 2048
static u16 wvram_store[512][WS_STRIDE];
static u16 (*wvram)[WS_STRIDE] = wvram_store;
static u16 *tgt = &vram_store[0][0];
static int tgt_stride = 1024;
static void ws_fill(int x, int y, int w, int h, u16 c);
extern int port_frameskip, port_skip_draw;
static void ws_mirror_write(int x, int y, int w, int h);
/* runtime/ws_topdown.c on OpenGL: where the next port_strip_n sprites (an overhead map's strips) take their texels */
const PortTexRep *port_strip_rep[PORT_STRIPS];
int port_strip_n, port_strip_i;
/* Writes one pixel, with the mask bit and the semi-transparency of the console's GPU. */
static inline void plot(int x, int y, u16 c, int semi) {
    u16 *d = tgt + y * tgt_stride + x;
    if (gs.check_mask && (*d & 0x8000)) return;
    if (semi) c = blend(*d, c, gs.abr);
    *d = c | (gs.set_mask ? 0x8000 : 0);
}
/* Turns a 24-bit colour into the console's 15 bits. */
static inline u16 rgb24to15(u32 c) {
    return (u16)(((c >> 3) & 31) | (((c >> 11) & 31) << 5) | (((c >> 19) & 31) << 10));
}

/* texel fetch for the current primitive's page/CLUT; returns 0 for "transparent" (raw 0x0000) */
static int tp_x, tp_y, tp_depth, clut_x, clut_y;
/* Reads a texture pixel, with the texture window applied. */
static inline u16 texel(int u, int v) {
    u &= 255;
    v &= 255;
    u = (u & ~(gs.twmx * 8)) | ((gs.twox & gs.twmx) * 8);
    v = (v & ~(gs.twmy * 8)) | ((gs.twoy & gs.twmy) * 8);
    if (tp_depth == 0) {
        u16 w = vram[(tp_y + v) & 511][(tp_x + (u >> 2)) & 1023];
        int i = (w >> ((u & 3) * 4)) & 15;
        return clut_y == PORT_CLUT_Y ? port_prompt_clut[(clut_x + i) % (PORT_CLUT_ROWS * 16)]
                                     : vram[clut_y][(clut_x + i) & 1023];
    } else if (tp_depth == 1) {
        u16 w = vram[(tp_y + v) & 511][(tp_x + (u >> 1)) & 1023];
        int i = (w >> ((u & 1) * 8)) & 255;
        return clut_y == PORT_CLUT_Y ? port_prompt_clut[(clut_x + (i & 15)) % (PORT_CLUT_ROWS * 16)]
                                     : vram[clut_y][(clut_x + i) & 1023];
    }
    return vram[(tp_y + v) & 511][(tp_x + u) & 1023];
}
/* Multiplies a texture colour by the polygon's colour. */
static inline u16 modulate(u16 t, int r, int g, int b) {
    int tr = ((t & 31) * r) >> 7,
        tg = (((t >> 5) & 31) * g) >> 7,
        tb = (((t >> 10) & 31) * b) >> 7;
    if (tr > 31) tr = 31;
    if (tg > 31) tg = 31;
    if (tb > 31) tb = 31;
    return (u16)(tr | (tg << 5) | (tb << 10) | (t & 0x8000));
}
/* Selects the texture page and palette for the software renderer. */
static void soft_use_texture(const GpuTex *t) {
    tp_x = t->tx;
    tp_y = t->ty;
    tp_depth = t->depth;
    clut_x = t->cx;
    clut_y = t->cy;
}

/* ------------------------------------------------------------------ triangles */
typedef GpuVtx Vtx;
/* --widescreen room picture strips */
static void ws_backdrop(const Vtx *a, int w, int h, int u, int v, const GpuTex *t);
static void ws_backdrop_over(int tx, int u, int v);
static void ws_backdrop_patch(int tx, int u, int v, int w);
static int ws_ov_bars;
/* --aspect auto on a 4:3 display (main.c): no columns to add, but the screen is to be filled, so the Small Strange
   Room's two black bars are drawn over with the room's own rows there too (ws_fill43); a 4:3 chosen by name keeps the
   disc's bars */
int port_ws_fill43;
static int ws_fill43_frame = -1;
static void ws_fill43(const Vtx *a, int w, int h, int u, int v, const GpuTex *t);
static int ws_ov_dy;       /* the picture's first row in the strips laid (rows over it: --zoom-out), else 0 */
static int ws_band_clip;   /* the sprite's rows down to the room's rows under it (ws_backdrop) */
static int ws_under_frame = -1,
           ws_under_y; /* rows laid under the picture this frame (--zoom-out): their first frame row (ws_backdrop) */
static int ws_ov_frame = -1,
           ws_ov_bx, ws_ov_y, ws_ov_h, ws_ov_sd;   /* the strips laid this frame (ws_backdrop) */

/* Software renderer: draws a triangle. */
static void soft_tri(const Vtx *a, const Vtx *b, const Vtx *c, int shade, const GpuTex *texp, int semi, int raw) {
    int tex = texp != 0;
    if (tex) soft_use_texture(texp);
    /* edge functions on integer pixel centres, top-left fill rule */
    long long area = (long long)(b->x - a->x) * (c->y - a->y) - (long long)(c->x - a->x) * (b->y - a->y);
    if (area == 0) return;
    if (area < 0) {
        const Vtx *t = b;
        b = c;
        c = t;
        area = -area;
    }
    int minx = a->x,
        maxx = a->x,
        miny = a->y,
        maxy = a->y;
    if (b->x < minx) minx = b->x;
    if (b->x > maxx) maxx = b->x;
    if (c->x < minx) minx = c->x;
    if (c->x > maxx) maxx = c->x;
    if (b->y < miny) miny = b->y;
    if (b->y > maxy) maxy = b->y;
    if (c->y < miny) miny = c->y;
    if (c->y > maxy) maxy = c->y;
    if (minx < gs.x1) minx = gs.x1;
    if (maxx > gs.x2) maxx = gs.x2;
    if (miny < gs.y1) miny = gs.y1;
    if (maxy > gs.y2) maxy = gs.y2;
    if (minx > maxx || miny > maxy) return;
    /* attribute gradients (float: exact enough for 8-bit colours/UVs) */
    float inv = 1.0f / (float)area;
    #define GRAD(f, dx, dy) \
        float dx = ((float)(b->f - a->f) * (c->y - a->y) - (float)(c->f - a->f) * (b->y - a->y)) * inv; \
        float dy = ((float)(c->f - a->f) * (b->x - a->x) - (float)(b->f - a->f) * (c->x - a->x)) * inv;
    GRAD(r, drdx, drdy)
    GRAD(g, dgdx, dgdy)
    GRAD(b, dbdx, dbdy)
    GRAD(u, dudx, dudy)
    GRAD(v, dvdx, dvdy)
    #undef GRAD
    /* edge e(p) = (q1-q0) x (p-q0); inside when e > 0, or e == 0 on a top/left edge */
    const Vtx *E[3][2] = { { b, c }, { c, a }, { a, b } };
    int bias[3];
    for (int k = 0; k < 3; k++) {
        int dx = E[k][1]->x - E[k][0]->x,
            dy = E[k][1]->y - E[k][0]->y;
        int topleft = (dy < 0) || (dy == 0 && dx > 0);
        bias[k] = topleft ? 0 : -1;
    }
    u16 flat = shade ? 0 : rgb24to15((u32)a->r | ((u32)a->g << 8) | ((u32)a->b << 16));
    /* the edge functions are stepped along the row in 32-bit integers (the decoder limits a primitive to 1023 x 511, so
       every product stays far below 2^31: the same values as computing each pixel's in 64 bits), and a row ends at the
       first pixel past its inside span (the triangle is convex) */
    int ex[3], ey[3];
    for (int k = 0; k < 3; k++) {
        ex[k] = E[k][1]->x - E[k][0]->x;
        ey[k] = E[k][1]->y - E[k][0]->y;
    }
    for (int y = miny; y <= maxy; y++) {
        int e0 = ex[0] * (y - E[0][0]->y) - ey[0] * (minx - E[0][0]->x) + bias[0];
        int e1 = ex[1] * (y - E[1][0]->y) - ey[1] * (minx - E[1][0]->x) + bias[1];
        int e2 = ex[2] * (y - E[2][0]->y) - ey[2] * (minx - E[2][0]->x) + bias[2];
        int seen = 0;
        for (int x = minx; x <= maxx; x++, e0 -= ey[0], e1 -= ey[1], e2 -= ey[2]) {
            /* with area > 0 every edge function is positive inside (cyclic cross products) */
            if ((e0 | e1 | e2) < 0) {
                if (seen) break;
                continue;
            }
            seen = 1;
            float fx = (float)(x - a->x),
                  fy = (float)(y - a->y);
            int r = a->r,
                g = a->g,
                bb = a->b;
            if (shade) {
                r = (int)(a->r + drdx * fx + drdy * fy + 0.5f);
                g = (int)(a->g + dgdx * fx + dgdy * fy + 0.5f);
                bb = (int)(a->b + dbdx * fx + dbdy * fy + 0.5f);
                if (r < 0) r = 0;
                if (r > 255) r = 255;
                if (g < 0) g = 0;
                if (g > 255) g = 255;
                if (bb < 0) bb = 0;
                if (bb > 255) bb = 255;
            }
            if (tex) {
                int u = (int)(a->u + dudx * fx + dudy * fy + 0.5f),
                    v = (int)(a->v + dvdx * fx + dvdy * fy + 0.5f);
                u16 t = texel(u, v);
                if (!t) continue;
                if (!raw) t = modulate(t, r, g, bb);
                plot(x, y, t, semi && (t & 0x8000));
            } else {
                u16 c = shade ? rgb24to15((u32)r | ((u32)g << 8) | ((u32)bb << 16)) : flat;
                plot(x, y, c, semi);
            }
        }
    }
}

/* ------------------------------------------------------------------ rectangles, lines, fill, copy */
static void soft_rect(int x0, int y0, int w, int h, u32 col, const GpuTex *texp, int u0, int v0, int semi, int raw) {
    int tex = texp != 0;
    if (tex) soft_use_texture(texp);
    u16 flat = rgb24to15(col);
    int r = col & 255,
        g = (col >> 8) & 255,
        b = (col >> 16) & 255;
    for (int j = 0; j < h; j++) {
        int y = y0 + j;
        if (y < gs.y1 || y > gs.y2) continue;
        for (int i = 0; i < w; i++) {
            int x = x0 + i;
            if (x < gs.x1 || x > gs.x2) continue;
            if (tex) {
                u16 t = texel(u0 + i, v0 + j);
                if (!t) continue;
                if (!raw) t = modulate(t, r, g, b);
                plot(x, y, t, semi && (t & 0x8000));
            } else
                plot(x, y, flat, semi);
        }
    }
}
/* Software renderer: draws a line. */
static void soft_line(int x0, int y0, u32 c0, int x1, int y1, u32 c1, int shade, int semi) {
    int dx = x1 - x0,
        dy = y1 - y0,
        adx = dx < 0 ? -dx : dx,
        ady = dy < 0 ? -dy : dy;
    int n = adx > ady ? adx : ady;
    for (int i = 0; i <= n; i++) {
        int x = n ? x0 + (dx * i + (dx >= 0 ? n / 2 : -n / 2)) / n : x0;
        int y = n ? y0 + (dy * i + (dy >= 0 ? n / 2 : -n / 2)) / n : y0;
        if (x < gs.x1 || x > gs.x2 || y < gs.y1 || y > gs.y2) continue;
        u32 c = c0;
        if (shade && n) {
            int r = (c0 & 255) + (((int)(c1 & 255) - (int)(c0 & 255)) * i) / n;
            int g = ((c0 >> 8) & 255) + (((int)((c1 >> 8) & 255) - (int)((c0 >> 8) & 255)) * i) / n;
            int b = ((c0 >> 16) & 255) + (((int)((c1 >> 16) & 255) - (int)((c0 >> 16) & 255)) * i) / n;
            c = r | (g << 8) | (b << 16);
        }
        plot(x, y, rgb24to15(c), semi);
    }
}
/* Software renderer: fills a rectangle of VRAM. */
static void soft_fill(int x, int y, int w, int h, u16 c) {
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) vram[(y + j) & 511][(x + i) & 1023] = c;
}
/* Software renderer: copies a rectangle of VRAM. */
static void soft_copy(int sx, int sy, int dx, int dy, int w, int h) {
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++)
        vram[(dy + j) & 511][(dx + i) & 1023] = vram[(sy + j) & 511][(sx + i) & 1023];
}
/* Software renderer: nothing to start. */
static int soft_start(void) { return 0; }
/* Renderer call that the software renderer does not need. */
static void soft_nop_rect(int x, int y, int w, int h) {
    (void)x;
    (void)y;
    (void)w;
    (void)h;
}
/* Renderer call that the software renderer does not need. */
static void soft_nop(void) { }
/* Software renderer: nothing to do, the window shows VRAM itself. */
static int soft_present(int dx, int dy, int dw, int dh, int masked) {
    (void)dx;
    (void)dy;
    (void)dw;
    (void)dh;
    (void)masked;
    return 0;
}
const GpuBackend port_gpu_soft = { "software", soft_start, soft_nop, soft_tri, soft_rect, soft_line, soft_fill,
                                   soft_copy, soft_nop_rect, soft_nop_rect, soft_nop, soft_present, 0 };

/* ================================================================== the decoder (shared by the backends) */
/* --fps (hfr.inc): while hfr_rec is set, every drawing operation is also recorded for the interpolated presents */
static int hfr_rec;
static int zoom_drop_flat;   /* set by zoom_room */
/* PORT_HFR_TEST_CUT=FRAME:DX (test hook, --fps only): every polygon from FRAME on moved by DX, a camera cut */
static int hfr_test_cut_frame, hfr_test_cut_dx;
static void hfr_poly(const Vtx *v, int nv, int shade, const GpuTex *t, int semi, int raw);
static void hfr_rect(int x, int y, int w, int h, u32 col, const GpuTex *t, int u0, int v0, int semi, int raw);
static void hfr_line(int x0, int y0, u32 c0, int x1, int y1, u32 c1, int shade, int semi);
static void hfr_fill(int x, int y, int w, int h, u16 c, int wide);
static void hfr_copy(int sx, int sy, int dx, int dy, int w, int h);
static void hfr_upload(int x, int y, int w, int h, int wide);
static void hfr_wsdown(int wx, int wy, int vx, int vy, int w, int h);
static void tex_patch_pre(int x, int y, int w, int h);
static void tex_patch_idle(void);
/* GPU command: fill a rectangle. */
static void fill(u32 col, u32 xy, u32 wh) {
    int x = xy & 0x3F0,
        y = (xy >> 16) & 0x1FF,
        w = ((wh & 0x3FF) + 15) & ~15,
        h = (wh >> 16) & 0x1FF;
    if (w && h) {
        tex_patch_pre(x, y, w, h);
        if (port_texpack_on) port_texpack_write(x, y, w, h, 0);
        be->fill(x, y, w, h, rgb24to15(col));
        if (hfr_rec) hfr_fill(x, y, w, h, rgb24to15(col), 0);
        ws_fill(x, y, w, h, rgb24to15(col));
    }
}
/* GPU command: copy a rectangle inside VRAM. */
static void copy(u32 s, u32 d, u32 wh) {
    int sx = s & 1023,
        sy = (s >> 16) & 511,
        dx = d & 1023,
        dy = (d >> 16) & 511;
    int w = ((wh & 0xFFFF) - 1) & 1023,
        h = (((wh >> 16) - 1) & 511);
    w++;
    h++;
    if (port_texpack_on) port_texpack_copy(sx, sy, dx, dy, w, h);
    be->copy(sx, sy, dx, dy, w, h);
    if (hfr_rec) hfr_copy(sx, sy, dx, dy, w, h);
}
/* the GPU drops polygons and lines larger than 1023x511 (the distance between any two vertices) */
static int too_big(const Vtx *v, int n) {
    int minx = v[0].x,
        maxx = v[0].x,
        miny = v[0].y,
        maxy = v[0].y;
    for (int i = 1; i < n; i++) {
        if (v[i].x < minx) minx = v[i].x;
        if (v[i].x > maxx) maxx = v[i].x;
        if (v[i].y < miny) miny = v[i].y;
        if (v[i].y > maxy) maxy = v[i].y;
    }
    return maxx - minx > 1023 || maxy - miny > 511;
}
/* host-side VRAM writes (LoadImage & co.) go through here so the backend can mirror them */
static void vram_write_rect(int x, int y, int w, int h, const u16 *s) {
    if (port_texpack_on) port_texpack_write(x, y, w, h, s);
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) vram[(y + j) & 511][(x + i) & 1023] = *s++;
    be->vram_written(x, y, w, h);
    if (hfr_rec) hfr_upload(x, y, w, h, 0);
    ws_mirror_write(x, y, w, h);
}

/* prompts.c: the menus' button icons, patched in VRAM after an upload covers them; their primitives get the port
   CLUT */
extern int port_prompt_icons_on;
extern void port_prompt_vram_upload(const unsigned short *, int, int, int, int,
                                    void (*)(int, int, int, int, const unsigned short *));
extern int port_prompt_tex_clut(int tx, int ty, int u0, int v0, int u1, int v1);   /* 0 or 1 + port CLUT row */
static void prompt_write(int x, int y, int w, int h, const unsigned short *s) { vram_write_rect(x, y, w, h, s); }
extern void port_subscreen_es_upload(const unsigned short *, int, int, int, int,
                                     void (*)(int, int, int, int, const unsigned short *));
/* Limited Run's Steam images turn the square button's pink (entry 9 of the font palettes, 0x421F) into orange 0x22DE,
   for their own letters (docs/STEAM.md section 3); the port draws the button glyphs itself, so the disc's pink comes
   back here.  Known by the entries around it (6 the disc, 7 blue, 8 green, 10 red): no retail palette holds them */
static void steam_square_colour(int x, int y, int w, int h) {
    static const u16 pink = 0x421F;
    for (int j = 0; j < h; j++) {
        const u16 *row = &vram[(y + j) & 511][x];
        for (int i = 3; i + 1 < w; i++)
            if (row[i] == 0x22DE && row[i - 1] == 0x03E0 && row[i - 2] == 0x7E4D && row[i - 3] == 0x14A5
                && row[i + 1] == 0x297F)
                vram_write_rect(x + i, y + j, 1, 1, &pink);
    }
}
/* After a picture is loaded into VRAM, changes the button symbols it contains. */
static void prompt_upload(int x, int y, int w, int h) {
    if (x + w <= 1024) steam_square_colour(x, y, w, h);
    /* runtime/subscreen_es.c */
    if (x + w <= 1024 && y + h <= 512) port_subscreen_es_upload(&vram[0][0], x, y, w, h, prompt_write);
    if (x + w <= 1024 && y + h <= 512) port_prompt_vram_upload(&vram[0][0], x, y, w, h, prompt_write);
}

/* ------------------------------------------------------------------ GP0 decoder */
static inline int sx11(u32 v) { return ((s32)(v << 21)) >> 21; }

/* widescreen redirection: active while the drawing area is a 320-wide, >= 200-line buffer at (ax, ay) at the displayed
   x; its wide copy sits in wvram at columns 2*ax .. 2*ax + 320 + 2*pad - 1 (so buffers side by side never meet) */
static int ws_on, ws_drew, ws_dx, ws_ax, ws_ay, ws_ah, ws_saved[6];
/* --zoom-out (docs/PORT.md "Zoom out"): the wide plane also takes port_zoom_top rows above the frame and port_zoom_bot
   below it.  Its rows are then the frame's VRAM rows less WSS (128), so a 256-row buffer at y 256 and 128 rows on each
   side fit in its 512 */
int port_zoom_top, port_zoom_bot,
    port_zoom_on;   /* (main.c: --zoom-out given; the plane's row shift stays the same in every room) */
#define WSS (port_zoom_on ? 128 : 0)
#define WSZ (port_zoom_top + port_zoom_bot)
static u8 cur_drawenv[0x5C], cur_dispenv[0x14];
static int ws_dispx[4], ws_ndispx;          /* every x a DISPENV has shown (Tombi flips between x 384 and 704) */
static struct { int x, y, h; } ws_areas[8]; static int ws_nareas;   /* the buffers that have a wide copy */
static void ws_note_disp(int x) {
    for (int i = 0; i < ws_ndispx; i++) if (ws_dispx[i] == x) return;
    if (ws_ndispx < 4) ws_dispx[ws_ndispx++] = x;
}
/* where a displayed buffer's wide copy starts in wvram: 2*ax while the copies fit side by side (16:9, 21:9);
   wider (32:9, 854 columns) Tombi's two buffers (x 384 and 704) would overlap, so each gets its own 1024-column half
   of the 2048-wide plane instead (by x: below 512 the left half) */
static int ws_base(int ax) {
    /* (the pica backend's wide plane is a 1024-column target: a half each, so 96 columns a side at most) */
    if (be == &port_gpu_pica) return ax < 512 ? 0 : 512;
    if (2 * port_widescreen <= 320) return 2 * ax;
    return ax < 512 ? 0 : 1024;
}
int port_ws_frame_rows(void) { return ws_ah >= 200 ? ws_ah : 256; }   /* (runtime/ws_topdown.c) */
static int ws_area(void) {                 /* (only at a displayed x: a 320-wide off-screen target is a texture) */
    int shown = 0;
    if (!port_widescreen) return 0;
    for (int i = 0; i < ws_ndispx; i++) if (ws_dispx[i] == gs.x1) shown = 1;
    return shown && gs.x2 - gs.x1 + 1 == 320 && gs.y2 - gs.y1 + 1 >= 200 && (be == &port_gpu_soft || be->ws_present);
}
/* Before a drawing packet: moves the clip area to the wide frame buffer when it belongs to the wide picture. */
static void ws_begin(void) {
    ws_on = ws_area();
    if (!ws_on) return;
    ws_ax = gs.x1;
    ws_ay = gs.y1;
    ws_ah = gs.y2 - gs.y1 + 1;
    {
        int i;
        for (i = 0; i < ws_nareas; i++)
            if (ws_areas[i].x == ws_ax && ws_areas[i].y == ws_ay) break;
        if (i == ws_nareas && i < 8) {
            ws_areas[i].x = ws_ax;
            ws_areas[i].y = ws_ay;
            ws_areas[i].h = ws_ah;
            ws_nareas++;
        }
    }
    ws_dx = ws_base(gs.x1) - gs.x1 + port_widescreen;
    ws_drew = 1;
    ws_saved[0] = gs.x1;
    ws_saved[1] = gs.x2;
    ws_saved[4] = gs.y1;
    ws_saved[5] = gs.y2;
    gs.y1 = ws_ay - WSS - port_zoom_top;
    gs.y2 = ws_ay + ws_ah - 1 - WSS + port_zoom_bot;
    gs.x1 = ws_base(ws_ax);
    gs.x2 = ws_base(ws_ax) + 320 + 2 * port_widescreen - 1;
    tgt = &wvram[0][0];
    tgt_stride = WS_STRIDE;
    gs.wide = 1;
}
/* After a drawing packet: puts the clip area back. */
static void ws_end(void) {
    if (!ws_on) return;
    if (gs.x1 == ws_base(ws_ax)) gs.x1 = ws_saved[0];           /* (an E3/E4 inside the packet keeps its new value) */
    if (gs.x2 == ws_base(ws_ax) + 320 + 2 * port_widescreen - 1) gs.x2 = ws_saved[1];
    if (gs.y1 == ws_ay - WSS - port_zoom_top) gs.y1 = ws_saved[4];
    if (gs.y2 == ws_ay + ws_ah - 1 - WSS + port_zoom_bot) gs.y2 = ws_saved[5];
    tgt = &vram[0][0];
    tgt_stride = 1024;
    gs.wide = 0;
    ws_on = 0;
}
/* the 4:3 middle of a wide buffer back into vram (after each ordering table: StoreImage, VRAM copies and textures
   made from the frame read vram), and host writes into a display buffer forward into the wide one */
static void ws_sync_down(void) {
    if (!ws_drew) return;
    ws_drew = 0;
    if (hfr_rec) hfr_wsdown(ws_base(ws_ax) + port_widescreen, ws_ay - WSS, ws_ax, ws_ay, 320, ws_ah);
    if (be->ws_copy_down) {
        be->ws_copy_down(ws_base(ws_ax) + port_widescreen, ws_ay - WSS, ws_ax, ws_ay, 320, ws_ah);
        return;
    }
    for (int j = 0; j < ws_ah; j++)
        memcpy(&vram[(ws_ay + j) & 511][ws_ax], &wvram[(ws_ay + j - WSS) & 511][ws_base(ws_ax) + port_widescreen], 320 * 2);
}
/* Copies what is written in VRAM to the wide frame buffer too. */
static void ws_mirror_write(int x, int y, int w, int h) {
    for (int k = 0; k < ws_nareas; k++) {
        int ax = ws_areas[k].x,
            ay = ws_areas[k].y,
            ah = ws_areas[k].h;
        for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
            int vx = x + i,
                vy = (y + j) & 511;
            if (vx < ax || vx >= ax + 320 || vy < ay || vy >= ay + ah) continue;
            wvram[(vy - WSS) & 511][ws_base(ax) + port_widescreen + vx - ax] = vram[vy][vx & 1023];
        }
        {
            int x1 = x > ax ? x : ax,
                x2 = x + w < ax + 320 ? x + w : ax + 320,
                y1 = y > ay ? y : ay,
                y2 = y + h < ay + ah ? y + h : ay + ah;
            if (x1 < x2 && y1 < y2) {
                int wx = ws_base(ax) + port_widescreen + x1 - ax;
                if (be->ws_upload) be->ws_upload(wx, y1 - WSS, x2 - x1, y2 - y1, &wvram[y1 - WSS][wx], WS_STRIDE);
                if (hfr_rec) hfr_upload(wx, y1 - WSS, x2 - x1, y2 - y1, 1);
            }
        }
    }
}
/* a GP0 02 / isbg / ClearImage fill that covers a whole display buffer clears the wide copy too */
/* AREA02 s4: the game's clear colour (15-bit), drawn under the room's picture; -1 = no */
static int ws_under = -1;
/* Fills the wide frame buffer when the game clears the screen. */
static void ws_fill(int x, int y, int w, int h, u16 c) {
    if (!port_widescreen || w < 320 || h < 200) return;
    {   /* the Million-Year-Old Man's room (AREA02 s4) clears to grey 424242.  That grey is part of the picture: 16 of
           its palette entries (176..191) are transparent, about 3500 pixels of stones and floor that show the clear
           colour.  The picture's vignette has black corners, so the wide strips are cleared black (the user's call),
           and the grey is drawn under the picture's two sprites instead (GP0 rectangles below, ws_under). */
        const u8 *g = (const u8 *)port_ram_ptr(PORT_A_GAME);
        ws_under = -1;
        if (*(const u16 *)g == 2 && *(const u16 *)(g + 2) == 4) {
            ws_under = c;
            c = 0;
        }
        /* --zoom-out, Evil Pig area 5 (AREA14 s4): the sky's strip starts a shade darker than the clear colour, a line
           across the frame with the rows above shown: they take the colour of the strip's first row */
        if (port_zoom_top > 0 && *(const u16 *)g == 14 && *(const u16 *)(g + 2) == 4) c = 31 | 13 << 5;
    }
    {
        /* research: PORT_WSCLEAR=7C1F (15-bit colour, hex) clears the wide copy with that colour instead, so what no
           primitive covers shows in the frame dumps (how the rooms whose model ends inside the wide frame were
           found) */
        static int wc = -2;
        if (wc == -2) {
            const char *e = getenv("PORT_WSCLEAR");
            wc = e ? (int)strtol(e, 0, 16) : -1;
        }
        if (wc >= 0) c = (u16)wc;
    }
    y -= WSS + port_zoom_top;   /* (--zoom-out: the rows above and below the frame too) */
    h += WSZ;
    for (int ax = x; ax + 320 <= x + w && ax + 320 <= 1024; ax += 320) {
        if (hfr_rec) hfr_fill(ws_base(ax), y, 320 + 2 * port_widescreen, h, c, 1);
        if (be->ws_fill)
            be->ws_fill(ws_base(ax), y, 320 + 2 * port_widescreen, h, c);
        else
            for (int j = 0; j < h; j++)
                for (int i = 0; i < 320 + 2 * port_widescreen; i++) wvram[(y + j) & 511][ws_base(ax) + i] = c;
    }
}
/* --stereo (experimental; the pica backend, so the 3DS): each ordering table is drawn twice, the left eye's into VRAM
   as always and the right eye's into a target of its own (gpu_pica.c, PState.wide 2), things shifted apart by their
   depth.  A polygon's vertices by the GTE's SZ (below); a sprite or a rectangle, which the GTE did not project, by its
   place in the drawing order (far first).  port_stereo_k scales it (the 3DS's 3D slider; 0: one pass, as without) */
static int st_dx;   /* this packet's right eye shift by its place in the drawing order (DrawOTag) */
int port_stereo_sh; /* the same as the backend's sh of a rectangle or a line (st_dx) */
/* a run of sprites, rectangles and fills keeps the shift of its first: a tile map, a menu's pieces, a top-down room's
   picture are runs of them side by side, which shifts by their places apart opened one-pixel gaps between */
static int st_run;
/* Stereo 3D: tells whether a drawing command starts a new depth. */
static int st_new_depth(unsigned c) {
    int flat = c == 0x02 || (c >= 0x60 && c < 0x80);
    if (c >= 0xE0 || c < 0x02 || (c > 0x02 && c < 0x20)) return 0;   /* (the environment: the run goes on) */
    int r = !(flat && st_run);
    st_run = flat;
    return r;
}
/* the depth of a projected vertex: the GTE notes each one's screen point and SZ (runtime/gte.c), the decoder looks a
   polygon's vertices up: a mesh's shared vertices then get the same shift, so its polygons stay joined.  Two tables,
   by the parity of the frame that built them (a table is drawn the frame after) */
int port_stereo_on;
float port_stereo_k = 1.0f;
static int st_eye;                                  /* 1: this table is drawn for both eyes (the shifts are noted) */
/* the widest shift between the eyes (pixels, k = 1); the SZ at the screen's plane */
static float st_s = 16.0f,
             st_zf = 550.0f;
#define STH 8192
static struct { short x, y; unsigned short z, ok; } sth[2][STH];
/* Stereo 3D: hash of a screen position. */
static unsigned sth_hash(int x, int y) {
    return ((unsigned)(x & 0x7FF) * 73856093u ^ (unsigned)(y & 0x7FF) * 19349663u) & (STH - 1);
}
static unsigned st_notes;   /* vertices the GTE projected (a screen without any is flat: a menu, a 2D screen) */
int port_stereo_flat;       /* the last table drawn had no depth: its right eye is its left one (n3ds/pica_c3d.c) */
void port_stereo_note(int x, int y, unsigned z) {
    st_notes++;
    unsigned h = sth_hash(x, y);
    int p = port_frame & 1;
    for (int k = 0; k < 4; k++, h = (h + 1) & (STH - 1))
        if (sth[p][h].ok != (unsigned short)(port_frame | 1) || (sth[p][h].x == x && sth[p][h].y == y)) {
            sth[p][h].x = (short)x;
            sth[p][h].y = (short)y;
            sth[p][h].z = (unsigned short)z;
            sth[p][h].ok = (unsigned short)(port_frame | 1);
            return;
        }
}
static int st_lookup(int x, int y) {   /* the shift of a vertex at this screen point, or -9999 */
    for (int q = 0; q < 2; q++) {
        int p = (port_frame - 1 + q) & 1;
        unsigned h = sth_hash(x, y);
        for (int k = 0; k < 4; k++, h = (h + 1) & (STH - 1)) {
            int age = (unsigned short)(port_frame | 1) - sth[p][h].ok;
            if (sth[p][h].ok && age >= -2 && age <= 4 && sth[p][h].x == x && sth[p][h].y == y) {
                float z = sth[p][h].z ? sth[p][h].z : 1;
                /* the right eye's shift (the left eye's picture is the game's own): + behind the screen, - in front */
                float S = st_s * port_stereo_k,
                      disp = S * (1.0f - st_zf / z);
                if (disp < -S * 0.5f) disp = -S * 0.5f;
                return (int)(disp + (disp >= 0 ? 0.5f : -0.5f));
            }
        }
    }
    return -9999;
}
/* Reads a packet's vertex and applies the drawing offset and the wide picture's shift. */
static void vertex(Vtx *o, u32 w) {
    o->x = sx11(w) + gs.ox;
    o->y = sx11(w >> 16) + gs.oy;
    if (ws_on) {
        o->x += ws_dx;
        o->y -= WSS;
    }
    o->sh = st_dx;
    if (st_eye) {
        int s = st_lookup(sx11(w), sx11(w >> 16));
        if (s != -9999) o->sh = s;
    }
}
/* Reads a packet's colour. */
static void color(Vtx *o, u32 c) {
    o->r = c & 255;
    o->g = (c >> 8) & 255;
    o->b = (c >> 16) & 255;
}

/* --widescreen: an untextured tile or quad that covers the whole 4:3 width (pause dimming, fades to black/white,
   screen flashes and wipes) is stretched over the side strips too; anything narrower is left alone */
/* (--zoom-out: one that covers most of the frame's height is stretched over the rows above and below it as well) */
static void ws_full_height(int *y, int *h) {
    int T = ws_ay - WSS,
        B = T + ws_ah;
    if (!WSZ || *h < 200) return;
    if (*y <= T + 16 && *y > T - port_zoom_top) {
        *h += *y - (T - port_zoom_top);
        *y = T - port_zoom_top;
    }
    if (*y + *h >= B - 40 && *y + *h < B + port_zoom_bot) *h = B + port_zoom_bot - *y;
}
/* Widens a rectangle that covers the whole 4:3 screen to the wide picture. */
static void ws_full_width_rect(int *x, int *y, int *w, int *h) {
    int L = ws_ax + ws_dx,
        R = L + 320;
    if (*x > L || *x + *w < R) return;
    ws_full_height(y, h);
    if (*x > L - port_widescreen) {
        *w += *x - (L - port_widescreen);
        *x = L - port_widescreen;
    }
    if (*x + *w < R + port_widescreen) *w = R + port_widescreen - *x;
}
/* Widens a quad that covers the whole 4:3 screen to the wide picture. */
static void ws_full_width_quad(Vtx *v) {
    int L = ws_ax + ws_dx,
        R = L + 320,
        i,
        l = 0,
        r = 0;
    for (i = 0; i < 4; i++) {
        if (v[i].x <= L)
            l++;
        else if (v[i].x >= R)
            r++;
        else
            return;
    }
    if (l != 2 || r != 2) return;
    for (i = 0; i < 4; i++) {
        if (v[i].x <= L && v[i].x > L - port_widescreen) v[i].x = L - port_widescreen;
        if (v[i].x >= R && v[i].x < R + port_widescreen) v[i].x = R + port_widescreen;
    }
    if (WSZ) {
        int y0 = v[0].y, y1 = v[0].y, ny, nh;
        for (i = 1; i < 4; i++) {
            if (v[i].y < y0) y0 = v[i].y;
            if (v[i].y > y1) y1 = v[i].y;
        }
        ny = y0;
        nh = y1 - y0;
        ws_full_height(&ny, &nh);
        for (i = 0; i < 4; i++) {
            if (v[i].y == y0) v[i].y = ny;
            else if (v[i].y == y1) v[i].y = ny + nh;
        }
    }
}

/* --widescreen sub-screens (Select menu screens, memory card, options): the game lays them out for 320 columns. While a
   sub-screen draws (port_ws_layout(), called each frame from its draw code), its frame chrome is spread over the wide
   plane: textured pieces left of the left cut move to the wide left edge, pieces right of the right cut to the wide
   right edge, and a chrome piece (a textured quad, or a sprite with one of the frame CLUTs) that crosses a cut is
   repeated outwards over the strip it opened (the wooden bars and stone walls continue, tiled from the game's own
   pieces); anything else stays put, so the content area simply gets wider.  Cuts are 4:3 frame columns. */
int port_ws_layout_frame = -100,
    port_ws_layout_l = 0x50,
    port_ws_layout_r = 0x11A,
    port_ws_layout_y = 512,
    port_ws_layout_boxes;
/* left / right cut of the frame chrome, the frame line where it ends, and below it: 0 = nothing is touched, 1 = the
   status page's boxes (CLUT 0x79D2: corners, edges and 136 / 128-px middles) widen outwards (left corners to the wide
   left edge, right corners to the right one, the middles tiled over the strips) and the content moves half a strip
   towards its side (left of the frame centre left, the rest right), so it stays centred in the wider boxes; in the
   full-width boxes from line 144 down it moves a whole strip left, keeping its margin */
void port_ws_layout(int left_cut, int right_cut, int below, int boxes) {
    port_ws_layout_frame = port_frame;
    port_ws_layout_l = left_cut;
    port_ws_layout_r = right_cut;
    port_ws_layout_y = below;
    port_ws_layout_boxes = boxes;
}
/* (the ordering table built in one frame is drawn in the next) */
static int ws_layout_active(void) { return ws_on && port_ws_layout_frame == port_frame - 1; }
/* primitive ranges the sub-screen code marks while it builds its ordering table (port/fixes.txt): the popup menus
   (subScreenDrawPopupMenu: their text, cursor and balloon frame stay whole where the game put them, mode 0), the top
   tabs (subScreenDrawTabs: kept together where the 4:3 frame has them, mode 0) and the event list's counters, page
   counter and page arrows at the foot of the left column (subScreenDrawEventCounters, subScreenDrawPageNumber: they
   move with it, mode 1).
   Kept per frame parity: the ordering table built in one frame is drawn in the next. */
static struct { const char *lo, *hi; int mode; } ws_marks[2][16];
static int ws_nmarks[2], ws_marks_frame[2];
/* Marks a range of drawing packets with how the wide picture must treat it. */
void port_ws_mark(const void *lo, const void *hi, int mode) {
    int b = port_frame & 1,
        k;
    if (ws_marks_frame[b] != port_frame) {
        ws_marks_frame[b] = port_frame;
        ws_nmarks[b] = 0;
    }
    for (k = 0; k < ws_nmarks[b]; k++)
        if (ws_marks[b][k].lo == (const char *)lo && ws_marks[b][k].mode == mode) {
            ws_marks[b][k].hi = hi;
            return;
        }
    if (ws_nmarks[b] < 16) {
        ws_marks[b][k].lo = lo;
        ws_marks[b][k].hi = hi;
        ws_marks[b][k].mode = mode;
        ws_nmarks[b]++;
    }
}
static int ws_mark_of(const void *pk) {        /* -1: not marked */
    int b = (port_frame - 1) & 1;
    if (ws_marks_frame[b] != port_frame - 1) return -1;
    for (int k = 0; k < ws_nmarks[b]; k++)
        if ((const char *)pk >= ws_marks[b][k].lo && (const char *)pk < ws_marks[b][k].hi) return ws_marks[b][k].mode;
    return -1;
}
#define WS_QUAD (-1)                           /* clut argument: a textured quad (the wooden bars) */
#define WS_FLAT (-2)                           /* clut argument: untextured */
/* what to do with a piece spanning frame columns [x0, x1) from frame line y0: returns the shift, and *tile = -1 / 1
   when it is repeated to the left / right of itself over [x0 - pad, x0) / [x1, x1 + pad) */
static int ws_layout_place(int x0, int x1, int y0, int clut, int *tile) {
    int L = ws_ax + ws_dx,
        a = port_ws_layout_l,
        b = port_ws_layout_r,
        P = port_widescreen,
        chrome;
    x0 -= L;
    x1 -= L;
    *tile = 0;
    if (y0 - gs.oy >= port_ws_layout_y) {
        if (!port_ws_layout_boxes || x1 - x0 >= 300) return 0;      /* (full-screen backgrounds stay) */
        if (clut == 0x79D2) {
            if (x1 <= 24) return -P;
            if (x0 >= 296) return P;
            if (x0 <= 24 && x1 > 24)
                *tile = -1;
            else if (x0 < 296 && x1 >= 296)
                *tile = 1;
            return 0;
        }
        /* the full-width boxes: left-aligned text keeps its margin */
        if (y0 - gs.oy >= 144) return -P;
        return x0 + x1 < 320 ? -P / 2 : P / 2;
    }
    if (clut == WS_FLAT) return 0;
    /* the popup menus over the left column (Usar -> warp places, etc.: subScreenDrawPopupMenu) stay whole: their text
       (CLUT 0x7C15) and balloon frame (drawBalloonFrame, CLUT rows 0x1E3.. at x 0x160) are content, not chrome */
    if (clut == 0x7C15 || (clut >= 0x78D6 && clut <= 0x7A16 && (clut & 0x3F) == 0x16)) return 0;
    chrome = clut == WS_QUAD || clut == 0x7812;
    /* (small marks just left of the cut belong to the content) */
    if (x1 <= a && (chrome || x0 < a - 16)) return -P;
    if (x0 >= b) return chrome ? P : 0;
    if (chrome && x0 <= a && x1 > a) *tile = -1;
    else if (chrome && x0 < b && x1 > b) *tile = 1;
    return 0;
}
/* Limits the drawing to a range of columns, or restores the previous limits. */
static void ws_layout_clip(int on, int c0, int c1, int *save) {
    if (on) {
        save[0] = gs.x1;
        save[1] = gs.x2;
        if (c0 > gs.x1) gs.x1 = c0;
        if (c1 - 1 < gs.x2) gs.x2 = c1 - 1;
    } else {
        gs.x1 = save[0];
        gs.x2 = save[1];
    }
}
static int unknown_cmds;
/* A polygon with nothing of the port's extras in play (poly_lean: set per ordering table by DrawOTag; no widescreen,
   no --fps recording, no texture pack / dump, no prompt icons) and wholly inside VRAM: decoded once and handed to
   the backend.  The general decoder below spends four times the instructions on it, and an Old 3DS a third of a
   drawn frame.  Returns the words used, 0: not taken (the general decoder then does it, the same way). */
static int poly_lean;
/* Draws a polygon packet when nothing special applies to it. */
static int poly_fast(const u32 *p, int n, u32 cmd) {
    const int shade = cmd & 0x10,
              quad = cmd & 8,
              tex = cmd & 4,
              semi = cmd & 2,
              raw = cmd & 1;
    const int nv = quad ? 4 : 3,
              need = 1 + nv * (1 + (tex ? 1 : 0) + (shade ? 1 : 0)) - (shade ? 1 : 0);
    if (n < need) return 0;
    /* (--widescreen: the wide plane's shift is all a polygon needs, but for the flat quads that are stretched to the
       frame's full width and a sub-screen's pieces laid out again: those stay the general decoder's.  A 3DS drew a
       wide frame in twice a 4:3 one's time with every polygon there) */
    const int wdx = ws_on ? ws_dx : 0;
    if (ws_on && ((!tex && quad) || ws_layout_active())) return 0;
    Vtx v[4];
    GpuTex t;
    int k = 1;
    u32 c = p[0],
        clut = 0,
        tpage = 0,
        ox = 0,
        oy = 0;
    for (int i = 0; i < nv; i++) {
        if (shade && i) c = p[k++];
        v[i].r = c & 255;
        v[i].g = (c >> 8) & 255;
        v[i].b = (c >> 16) & 255;
        u32 w = p[k++];
        v[i].x = sx11(w) + gs.ox + wdx;
        v[i].y = sx11(w >> 16) + gs.oy - (ws_on ? WSS : 0);
        v[i].sh = st_dx;
        if (st_eye) {
            int s = st_lookup(sx11(w), sx11(w >> 16));
            if (s != -9999) v[i].sh = s;
        }
        ox |= (u32)v[i].x;
        oy |= (u32)v[i].y;
        if (tex) {
            u32 uv = p[k++];
            v[i].u = uv & 255;
            v[i].v = (uv >> 8) & 255;
            if (i == 0) clut = uv >> 16;
            if (i == 1) tpage = uv >> 16;
        } else
            v[i].u = v[i].v = 0;
    }
    if (ox > 1023u || oy > 511u) return 0;   /* (inside VRAM: not over the GPU's size limit either) */
    if (tex) {
        if (PORT_CLUT_IS(clut)) return 0;
        set_texpage16(tpage);
        t.tx = tpg.tx;
        t.ty = tpg.ty;
        t.depth = tpg.tp;
        t.cx = (clut & 0x3F) * 16;
        t.cy = (clut >> 6) & 511;
        t.rep = 0;
    }
    const int sh = tex && raw ? 0 : shade;
    if (quad && be->quad && be->quad(v, sh, tex ? &t : 0, semi, raw)) return need;
    be->tri(&v[0], &v[1], &v[2], sh, tex ? &t : 0, semi, raw);
    if (quad) be->tri(&v[1], &v[2], &v[3], sh, tex ? &t : 0, semi, raw);
    return need;
}
/* Evil Pig area 5 (AREA14 s4), wide frames: the two rows of the far balloon wall (page 0x0F: quads with palettes 7C92 /
   7D12 in front, 7CD2 / 7D52 behind) end above the ground's falling edge at both ends of the room and, at 32:9 with the
   camera at a limit, short of the frame's side: the clear colour showed as an orange wedge.  With each quad: under the
   front row's lower quads the brown its texture ends in goes on down to the frame's end, and the rows get one more
   column where they fall short (the one that stands there elsewhere in the row).  Drawn just before the game's own quad,
   so all that is in front of the wall stays in front. */
/* Forest of 100 Flowers (AREA01 / AREA07 s0), wide frames: the top quad of one of the model's tree crowns, over the
   4:3 frame (x 2921..2984, y -697..-641, over the chest's side of the hut), has the same texel (135, 208) on its four corners, a
   flat patch.  It gets the texels the same quad has in every other crown. */
static int canopy_quad_on;  /* set each vblank (port_gpu_vblank) */
static int gp0(const u32 *p, int n);
/* Recognises the canopy's quads by their texture position. */
static int canopy_quad(const u32 *p) {
    static const u16 uv[4] = { 208 << 8 | 95, 239 << 8 | 95, 208 << 8 | 56, 239 << 8 | 56 };
    u32 q[9];
    memcpy(q, p, sizeof q);
    for (int i = 0; i < 4; i++) q[2 + 2 * i] = (p[2 + 2 * i] & 0xFFFF0000u) | uv[i];
    return gp0(q, 9);
}
/* Haunted Mansion, west side (AREA04 / AREA12 s1), wide frames: in the corner under the pier a small pool of the water's
   texture (its side, a tall narrow quad, and the surface behind it, a row of flat ones) shows as a light blue square at the
   frame's bottom edge; the 4:3 frame ends just above.  Both are drawn as the wall in the shade: the wall's page, its palette (the
   one of the last wall quad seen: the purified mansion has another), the texture laid by the screen from their common corner. */
static int inlet_on;        /* set each vblank (port_gpu_vblank) */
static int inlet_clut;
/* Recognises the inlet's quads by their texture and palette. */
static int inlet_quad(const u32 *p) {
    int g = p[0] >> 28 & 1, st = 2 + g, c = g ? 3 : 2;      /* the common corner: the side's 4th vertex, the surface's 3rd */
    int cx = (short)p[1 + c * st], cy = (short)(p[1 + c * st] >> 16), hi = inlet_clut == 0x7C4F;
    u32 q[12];
    for (int i = 0; i < 4; i++) {
        int x = (short)p[1 + i * st] - cx, y = (short)(p[1 + i * st] >> 16) - cy;
        int u = 160 + x, v = 48 + y * 2 / 3, k = (hi ? 0x54 : 0x3C) - y / 3;
        if (u < 0) u = 0;
        if (u > 255) u = 255;
        if (v < 0) v = 0;
        if (v > 255) v = 255;
        if (k < 0x10) k = 0x10;
        q[3 * i] = (i ? 0 : 0x3C000000u) | (u32)k * 0x10101u;
        /* its left edge 3 pixels over: the sea showed between it and the wall on the left */
        q[1 + 3 * i] = (p[1 + i * st] & 0xFFFF0000u) | (u16)(cx + x - (x < 3 ? 3 : 0));
        q[2 + 3 * i] = (u32)(v << 8 | u);
    }
    q[2] |= (u32)inlet_clut << 16;
    q[5] |= (((p[2 + st] >> 16) & ~0x1Fu) | 0x0E) << 16;
    return gp0(q, 12);
}
static int evil5_wall_on;   /* set each vblank (port_gpu_vblank) */
static int gp0(const u32 *p, int n);
/* Draws the wall of an Evil Pig's room again where the wide picture shows a gap. */
static void evil5_wall(const u32 *p) {
    static int busy;
    int clut = p[2] >> 16, front = clut == 0x7C92 || clut == 0x7D12;
    int x0 = 32767, x1 = -32768, y1 = -32768, u0 = 255, u1 = 0, v1 = 0;
    if (busy || (p[4] >> 16 & 0x1F) != 0x0F || !(front || clut == 0x7CD2 || clut == 0x7D52)) return;
    for (int i = 0; i < 4; i++) {
        int x = (short)p[1 + 2 * i], y = (short)(p[1 + 2 * i] >> 16), u = p[2 + 2 * i] & 255, v = p[2 + 2 * i] >> 8 & 255;
        if (x < x0) x0 = x;
        if (x > x1) x1 = x;
        if (y > y1) y1 = y;
        if (u < u0) u0 = u;
        if (u > u1) u1 = u;
        if (v > v1) v1 = v;
    }
    int cam = *(volatile short *)PORT_SPAD(0x176);
    /* the row's first column by where the camera is (measured: x -254 / -243 at the left limit, 114) */
    int first = front ? -254 - (cam - 114) * 41 / 100 : -243 - (cam - 114) * 37 / 100;
    int last = 458 - (cam - 526) * 37 / 100;   /* the back row's last column (458 at the right limit, 526) */
    int more = clut == (front ? 0x7C92 : 0x7D52) && x0 >= first - 5 && x0 <= first + 5, w = x1 - x0;
    int after = clut == 0x7D52 && x0 >= last - 5 && x0 <= last + 5;
    busy = 1;
    if (more || after) {
        u32 q[9];
        int nu0 = after ? 0 : front ? 128 : 64, nu1 = after ? 64 : front ? 190 : 125;
        memcpy(q, p, sizeof q);
        for (int i = 0; i < 4; i++) {
            int x = (short)p[1 + 2 * i], left = (int)(p[2 + 2 * i] & 255) == u0;
            q[1 + 2 * i] = (p[1 + 2 * i] & 0xFFFF0000u) | (u16)(after ? x + w : x - w);
            q[2 + 2 * i] = (p[2 + 2 * i] & 0xFFFFFF00u) | (u32)(left ? nu0 : nu1);
            q[2 + 2 * i] += front ? -(24u << 8) : 24u << 8;   /* that picture sits 24 rows off in the page */
        }
        q[2] = (q[2] & 0xFFFF) | (front ? 0x7D12u : 0x7CD2u) << 16;
        gp0(q, 9);
    }
    if (front && v1 >= (clut == 0x7D12 ? 140 : 160)) {
        int l = more ? x0 - w : x0;
        u32 q[5] = { 0x28314284, (u32)(u16)y1 << 16 | (u16)l, (u32)(u16)y1 << 16 | (u16)x1,
                     (u32)(u16)(y1 + 200) << 16 | (u16)l, (u32)(u16)(y1 + 200) << 16 | (u16)x1 };
        gp0(q, 5);
    }
    busy = 0;
}
/* port_t3d_draw (--tomba3d): the parts of a pixel of the triangle being drawn */
static const float (*t3d_frac)[2];
static const PortTexRep *t3d_rep;    /* OpenGL: the model's own texture */
static int t3d_swap, t3d_spun;       /* t3d_spun: hfr.inc leaves the figure where it is, unblended */
/* executes one command; returns the number of words it used (0 = ignore the rest of the packet) */
static int gp0(const u32 *p, int n) {
    u32 cmd = p[0] >> 24;
    if (evil5_wall_on && (cmd & 0xFC) == 0x2C && n >= 9) evil5_wall(p);
    if (inlet_on && ((cmd & 0xFC) == 0x3C && n >= 12 || (cmd & 0xFC) == 0x2C && n >= 9)) {
        int clut = p[2] >> 16, g = cmd >> 4 & 1;
        if (clut == 0x7DCF || clut == 0x7C4F) inlet_clut = clut;
        else if (clut == 0x7C10 && inlet_clut && (p[4 + g] >> 16 & 0x1F) == 0x0D) {
            inlet_quad(p);
            return g ? 12 : 9;
        }
    }
    if (canopy_quad_on && (cmd & 0xFC) == 0x2C && n >= 9 && p[2] >> 16 == 0x794B && (p[2] & 0xFFFF) == 0xD087
        && (p[4] & 0xFFFF) == 0xD087 && (p[6] & 0xFFFF) == 0xD087 && (p[8] & 0xFFFF) == 0xD087) return canopy_quad(p);
    if (zoom_drop_flat && p[0] == 0x28CCCCCC && n >= 5) return 5;   /* (zoom_room) */
    if (poly_lean && cmd >= 0x20 && cmd < 0x40) {
        int r = poly_fast(p, n, cmd);
        if (r) return r;
    }
    if (cmd >= 0x20 && cmd < 0x40) {                         /* polygon */
        int shade = cmd & 0x10,
            quad = cmd & 8,
            tex = cmd & 4,
            semi = cmd & 2,
            raw = cmd & 1;
        int nv = quad ? 4 : 3,
            per = 1 + (tex ? 1 : 0) + (shade ? 1 : 0);
        int need = 1 + nv * per - (shade ? 1 : 0);
        if (n < need) return 0;
        Vtx v[4];
        int k = 1;
        u32 clut = 0,
            tpage = 0;
        GpuTex t;
        for (int i = 0; i < nv; i++) {
            if (i == 0 || !shade)
                color(&v[i], p[0]);
            else
                color(&v[i], p[k++]);
            vertex(&v[i], p[k++]);
            if (tex) {
                u32 uv = p[k++];
                v[i].u = uv & 255;
                v[i].v = (uv >> 8) & 255;
                if (i == 0) clut = uv >> 16;
                if (i == 1) tpage = uv >> 16;
            } else
                v[i].u = v[i].v = 0;
        }
        if (tex) {
            set_texpage16(tpage);
            t.tx = tpg.tx;
            t.ty = tpg.ty;
            t.depth = tpg.tp;
            t.cx = (clut & 0x3F) * 16;
            t.cy = (clut >> 6) & 511;
            if (PORT_CLUT_IS(clut)) {
                t.cx = (0xFFFF - clut) * 16;
                t.cy = PORT_CLUT_Y;
            } else if (port_prompt_icons_on && t.depth == 0) {
                int u0 = 255,
                    u1 = 0,
                    v0 = 255,
                    v1 = 0;
                for (int i = 0; i < nv; i++) {
                    if (v[i].u < u0) u0 = v[i].u;
                    if (v[i].u > u1) u1 = v[i].u;
                    if (v[i].v < v0) v0 = v[i].v;
                    if (v[i].v > v1) v1 = v[i].v;
                }
                {
                    int r = port_prompt_tex_clut(t.tx, t.ty, u0, v0, u1, v1);
                    if (r) {
                        t.cx = (r - 1) * 16;
                        t.cy = PORT_CLUT_Y;
                    }
                }
            }
            t.rep = port_texpack_on && t.cy != PORT_CLUT_Y ? port_texpack_prim(&t, v, nv) : 0;
            if (t3d_rep) t.rep = t3d_rep;
        }
        if (tex && port_drawdump_path && t.cy != PORT_CLUT_Y) {                     /* --dump-draws (drawdump.c) */
            int u0 = 255,
                u1 = 0,
                v0 = 255,
                v1 = 0,
                x0 = 1 << 20,
                x1 = -(1 << 20),
                y0 = 1 << 20,
                y1 = -(1 << 20);
            for (int i = 0; i < nv; i++) {
                if (v[i].u < u0) u0 = v[i].u;
                if (v[i].u > u1) u1 = v[i].u;
                if (v[i].v < v0) v0 = v[i].v;
                if (v[i].v > v1) v1 = v[i].v;
                if (v[i].x < x0) x0 = v[i].x;
                if (v[i].x > x1) x1 = v[i].x;
                if (v[i].y < y0) y0 = v[i].y;
                if (v[i].y > y1) y1 = v[i].y;
            }
            port_drawdump(&vram[0][0], t.tx, t.ty, t.depth, t.cx, t.cy, tpage, clut, u0, v0, u1 - u0 + 1, v1 - v0 + 1,
                          x0, y0, x1 - x0, y1 - y0, semi ? 1 : 0, quad ? 1 : 0);
        }
        if (port_primlog_on) {   /* PORT_PRIMLOG (research) */
            int u0 = 255,
                u1 = 0,
                v0 = 255,
                v1 = 0,
                x0 = 1 << 20,
                x1 = -(1 << 20),
                y0 = 1 << 20,
                y1 = -(1 << 20);
            for (int i = 0; i < nv; i++) {
                if (v[i].u < u0) u0 = v[i].u;
                if (v[i].u > u1) u1 = v[i].u;
                if (v[i].v < v0) v0 = v[i].v;
                if (v[i].v > v1) v1 = v[i].v;
                if (v[i].x < x0) x0 = v[i].x;
                if (v[i].x > x1) x1 = v[i].x;
                if (v[i].y < y0) y0 = v[i].y;
                if (v[i].y > y1) y1 = v[i].y;
            }
            {
                int dx = gs.ox + (ws_on ? ws_dx : 0);
                port_primlog(tex ? tpage : -1, tex ? clut : -1, u0, v0, u1, v1, x0 - dx, y0 - gs.oy, x1 - dx,
                             y1 - gs.oy, quad ? 4 : 3);
            }
        }
        if (tex && raw) shade = 0;
        if (ws_on && tex && quad && ws_ov_frame == port_frame) ws_backdrop_over(t.tx, v[0].u, v[0].v);
        if (ws_on && !tex && quad) ws_full_width_quad(v);
        if (hfr_rec && hfr_test_cut_dx && port_frame >= hfr_test_cut_frame)
            for (int i = 0; i < nv; i++) v[i].x += hfr_test_cut_dx;
        {
            int dx = 0,
                tile = 0,
                w = 0,
                x0 = 0,
                x1 = 0,
                sv[2], c;
            if (ws_layout_active()) {
                int y0 = v[0].y;
                x0 = x1 = v[0].x;
                for (int i = 1; i < nv; i++) {
                    if (v[i].x < x0) x0 = v[i].x;
                    if (v[i].x > x1) x1 = v[i].x;
                    if (v[i].y < y0) y0 = v[i].y;
                }
                w = x1 - x0;
                {
                    /* a textured quad is chrome (the wooden bars) unless it belongs to a popup balloon
                       (drawBalloonFrame CLUTs) */
                    int cl = (int)(clut & 0xFFFF),
                        balloon = cl >= 0x78D6 && cl <= 0x7A16 && (cl & 0x3F) == 0x16;
                    int mk = ws_mark_of(p);
                    dx = mk == 0   ? 0
                         : mk == 1 ? -port_widescreen
                         : w > 0   ? ws_layout_place(x0, x1, y0,
                                                   tex && quad && !balloon ? WS_QUAD
                                                     : tex                   ? cl
                                                                             : WS_FLAT,
                                                     &tile)
                                   : 0;
                }
            }
            /* (a part of the picture the game draws again over the actors, with rows of its page past the
               picture's last one - the letterbox hid them: it stops where the rows laid under the picture start) */
            int ycl = 0,
                sy2 = gs.y2;
            if (ws_on && tex && quad && ws_under_frame == port_frame && ws_under_y - 1 < gs.y2) {
                extern int port_ws_front_piece(int, int, int);
                int ya = v[0].y,
                    yb = v[0].y;
                for (int i = 1; i < nv; i++) {
                    if (v[i].y < ya) ya = v[i].y;
                    if (v[i].y > yb) yb = v[i].y;
                }
                if (ya < ws_under_y && yb > ws_under_y && port_ws_front_piece(t.tx, v[0].u, v[0].v)) {
                    gs.y2 = ws_under_y - 1;
                    ycl = 1;
                }
            }
            /* the copies, then the piece itself */
            for (c = tile ? -(port_widescreen / (w ? w : 1) + 1) : 0; c <= 0; c++) {
                int off = c ? -c * tile * w : dx;
                if (c)
                    ws_layout_clip(1, tile < 0 ? x0 - port_widescreen : x1, tile < 0 ? x0 : x1 + port_widescreen, sv);
                for (int i = 0; i < nv; i++) v[i].x += off;
                if (hfr_rec) hfr_poly(v, nv, shade, tex ? &t : 0, semi, raw);
                if (quad && be->quad && !too_big(v, 3) && !too_big(v + 1, 3)
                    && be->quad(v, shade, tex ? &t : 0, semi, raw))
                    ;
                else {
                    if (t3d_frac) {   /* (--tomba3d: triangles whose corners keep their part of a pixel) */
                        memcpy(port_gpu_subpx, t3d_frac, sizeof port_gpu_subpx);
                        port_gpu_subpx_on = 1;
                    }
                    if (!too_big(v, 3)) be->tri(&v[0], &v[1], &v[2], shade, tex ? &t : 0, semi, raw);
                    if (t3d_frac) port_gpu_subpx_on = 0;
                    if (quad && !too_big(v + 1, 3)) be->tri(&v[1], &v[2], &v[3], shade, tex ? &t : 0, semi, raw);
                }
                for (int i = 0; i < nv; i++) v[i].x -= off;
                if (c) ws_layout_clip(0, 0, 0, sv);
            }
            if (ycl) gs.y2 = sy2;
        }
        return need;
    }
    if (cmd >= 0x40 && cmd < 0x60) {                         /* line / polyline */
        int shade = cmd & 0x10,
            poly = cmd & 8,
            semi = cmd & 2;
        int k = 1;
        u32 c0 = p[0] & 0xFFFFFF;
        Vtx a;
        if (n < 3) return 0;
        vertex(&a, p[k++]);
        for (;;) {
            u32 c1 = c0;
            Vtx b;
            if (shade) {
                if (k >= n) break;
                c1 = p[k] & 0xFFFFFF;
                if (poly && (p[k] & 0xF000F000u) == 0x50005000u) break;
                k++;
            }
            if (k >= n) break;
            if (poly && (p[k] & 0xF000F000u) == 0x50005000u) break;
            vertex(&b, p[k++]);
            if (!(b.x - a.x > 1023 || a.x - b.x > 1023 || b.y - a.y > 511 || a.y - b.y > 511)) {
                be->line(a.x, a.y, c0, b.x, b.y, c1, shade, semi);
                if (hfr_rec) hfr_line(a.x, a.y, c0, b.x, b.y, c1, shade, semi);
            }
            a = b;
            c0 = c1;
            if (!poly) break;
        }
        return poly ? n : k;
    }
    if (cmd >= 0x60 && cmd < 0x80) {                         /* rectangle / sprite */
        int size = (cmd >> 3) & 3,
            tex = cmd & 4,
            semi = cmd & 2,
            raw = cmd & 1;
        int need = 2 + (tex ? 1 : 0) + (size == 0 ? 1 : 0);
        if (n < need) return 0;
        Vtx a;
        vertex(&a, p[1]);
        int k = 2,
            u = 0,
            v = 0,
            w, h;
        GpuTex t;
        if (tex) {
            u32 uv = p[k++];
            u = uv & 255;
            v = (uv >> 8) & 255;
            t.cx = ((uv >> 16) & 0x3F) * 16;
            t.cy = (uv >> 22) & 511;
            if (PORT_CLUT_IS(uv >> 16)) {
                t.cx = (0xFFFF - (uv >> 16)) * 16;
                t.cy = PORT_CLUT_Y;
            }
            t.tx = tpg.tx;
            t.ty = tpg.ty;
            t.depth = tpg.tp;
        }
        if (size == 0) {
            w = p[k] & 0x3FF;
            h = (p[k] >> 16) & 0x1FF;
            k++;
        } else {
            w = h = size == 1 ? 1 : size == 2 ? 8 : 16;
        }
        if (tex && port_prompt_icons_on && t.depth == 0 && t.cy != PORT_CLUT_Y && w && h && w <= 256 && h <= 256) {
            int r = port_prompt_tex_clut(t.tx, t.ty, u, v, u + w - 1, v + h - 1);   /* 0, or 1 + the port CLUT row */
            if (r) {
                t.cx = (r - 1) * 16;
                t.cy = PORT_CLUT_Y;
            }
        }
        if (tex && port_drawdump_path && w && h && t.cy != PORT_CLUT_Y)            /* --dump-draws (drawdump.c) */
            port_drawdump(&vram[0][0], t.tx, t.ty, t.depth, t.cx, t.cy,
                          (tpg.tx >> 6) | (tpg.ty >> 8) << 4 | tpg.tp << 7, (p[2] >> 16) & 0xFFFF, u, v, w, h, a.x, a.y,
                          w, h, semi ? 1 : 0, 2);
        if (port_primlog_on)
            port_primlog(tex ? (tpg.tx >> 6) | (tpg.ty >> 8) << 4 | tpg.tp << 7 : -1,
                         tex ? (int)((p[2] >> 16) & 0xFFFF) : -1, u, v, u + w - 1, v + h - 1, a.x, a.y, a.x + w,
                         a.y + h, 1);
        if (tex)
            t.rep = port_texpack_on && w && h && t.cy != PORT_CLUT_Y
                        ? port_texpack_box(&t, u, v, (u + w - 1) & 255, (v + h - 1) & 255)
                        : 0;
        if (tex && port_rewilded_on && !t.rep) t.rep = port_rewilded_rep(&t, u, v, w, h);
        if (tex && port_strip_i < port_strip_n) t.rep = port_strip_rep[port_strip_i++];
        /* --zoom-out: the letterbox bars of a picture room (two black 320 x 16 tiles over the frame's first and last
           rows) are left out where the room's strips cover those rows: the picture goes on above there */
        if (ws_on && !tex && !semi && (port_zoom_top || ws_ov_bars) && w == 320 && h == 16 && !(p[0] & 0xF8F8F8)
            && ws_ov_frame == port_frame && (ws_ov_bars || (a.y >= ws_ov_y && a.y + h <= ws_ov_y + ws_ov_h)))
            return need;
        if (!ws_on && !tex && !semi && w == 320 && h == 16 && !(p[0] & 0xF8F8F8) && ws_fill43_frame == port_frame)
            return need;
        /* the top bar (frame rows 0-15) in every room the rows over the frame are shown: the game's letterbox of a
           224-line room, but those rows are the room's own, shown with the 64 over them (the user, 2026-12-17: a
           black stripe between the rows above and the picture, in the beach and in the 100 Year Old Man's hut) */
        if (ws_on && !tex && !semi && port_zoom_top && w == 320 && h == 16 && !(p[0] & 0xF8F8F8)
            && a.y == ws_ay - WSS)
            return need;
        if (ws_on && !tex && !semi && port_zoom_top && w == 320 && h == 16 && !(p[0] & 0xF8F8F8)) { /* (research: PORT_ZOOM_NOBARS, a picture room's hidden rows) */
            static int nb = -1;
            if (nb < 0) nb = getenv("PORT_ZOOM_NOBARS") != 0;
            if (nb) return need;
        }
        if (ws_on && !tex && w && h) ws_full_width_rect(&a.x, &a.y, &w, &h);
        if (w && h && ws_layout_active()) {
            int tile = 0,
                mk = ws_mark_of(p),
                sv[2];
            int dx = mk == 0 ? 0
                     : mk == 1
                         ? -port_widescreen
                         : ws_layout_place(a.x, a.x + w, a.y, tex ? (int)((p[2] >> 16) & 0xFFFF) : WS_FLAT, &tile);
            if (tile) for (int c = port_widescreen / w + 1; c >= 1; c--) {
                    ws_layout_clip(1, tile < 0 ? a.x - port_widescreen : a.x + w,
                                   tile < 0 ? a.x : a.x + w + port_widescreen, sv);
                    be->rect(a.x + c * tile * w, a.y, w, h, p[0] & 0xFFFFFF, tex ? &t : 0, u, v, semi, raw);
                    if (hfr_rec)
                        hfr_rect(a.x + c * tile * w, a.y, w, h, p[0] & 0xFFFFFF, tex ? &t : 0, u, v, semi, raw);
                    ws_layout_clip(0, 0, 0, sv);
            }
            a.x += dx;
        }
        if (ws_on && tex && ws_under > 0 && t.depth == 1 && h >= 200
            && !semi) /* AREA02 s4's picture (256 + 104 x 224, 8 bpp): see ws_fill */
        {
            u32 uc = (u32)(ws_under & 31) << 3 | (u32)((ws_under >> 5) & 31) << 11 | (u32)((ws_under >> 10) & 31) << 19;
            be->rect(a.x, a.y, w, h, uc, 0, 0, 0, 0, 1);
            if (hfr_rec) hfr_rect(a.x, a.y, w, h, uc, 0, 0, 0, 0, 1);
        }
        if (ws_on && tex && w == 256) {
            ws_band_clip = 0;
            ws_backdrop(&a, w, h, u, v, &t);
            /* (a picture drawn with rows of its page past its own, the Iron Castle hall: they stop where the room's
               rows under it start) */
            if (ws_band_clip > 0 && h > ws_band_clip) h = ws_band_clip;
        }
        if (port_ws_fill43 && !ws_on && !port_widescreen && tex && w == 256) ws_fill43(&a, w, h, u, v, &t);
        {   /* (a small menu key drawn bigger, in a 15 x 15 image: prompts.c port_prompt_big_icon) */
            extern int port_prompt_big_icon(int, int, int, int, int, int, int *, int *, const unsigned char **);
            extern unsigned short port_prompt_clut[];
            int cx, cy, row;
            const unsigned char *bi;
            if (tex && port_prompt_icons_on && t.depth == 0 && w && h && w <= 32 && h <= 32
                && (row = port_prompt_big_icon(t.tx, t.ty, u, v, u + w - 1, v + h - 1, &cx, &cy, &bi)) != 0) {
                for (int yy = 0; yy < 15; yy++)
                    for (int xx = 0; xx < 15;) {
                        int c = bi[yy * 15 + xx] & 15, e = xx + 1;
                        while (e < 15 && (bi[yy * 15 + e] & 15) == c) e++;
                        unsigned short cv = port_prompt_clut[(row - 1) * 16 + c];
                        if (c && cv) {
                            u32 rgb = (u32)(cv & 31) << 3 | (u32)(cv >> 5 & 31) << 11 | (u32)(cv >> 10 & 31) << 19;
                            be->rect(a.x + cx - 7 + xx, a.y + cy - 7 + yy, e - xx, 1, rgb, 0, 0, 0, 0, 1);
                            if (hfr_rec) hfr_rect(a.x + cx - 7 + xx, a.y + cy - 7 + yy, e - xx, 1, rgb, 0, 0, 0, 0, 1);
                        }
                        xx = e;
                    }
                return need;
            }
        }
        if (w && h) {
            be->rect(a.x, a.y, w, h, p[0] & 0xFFFFFF, tex ? &t : 0, u, v, semi, raw);
            if (hfr_rec) hfr_rect(a.x, a.y, w, h, p[0] & 0xFFFFFF, tex ? &t : 0, u, v, semi, raw);
        }
        if (ws_on && tex && w == 64 && ws_ov_frame == port_frame) ws_backdrop_patch(t.tx, u, v, w);
        return need;
    }
    switch (cmd) {
    case 0x00: case 0x01: return 1;                          /* nop, cache clear */
    case 0x02:
        if (n < 3) return 0;
        fill(p[0] & 0xFFFFFF, p[1], p[2]);
        return 3;
    case 0xE1:
        set_drawmode(p[0]);
        return 1;
    case 0xE2:
        gs.twmx = p[0] & 31;
        gs.twmy = (p[0] >> 5) & 31;
        gs.twox = (p[0] >> 10) & 31;
        gs.twoy = (p[0] >> 15) & 31;
        return 1;
    case 0xE3:
        gs.x1 = p[0] & 1023;
        gs.y1 = (p[0] >> 10) & 511;
        return 1;
    case 0xE4:
        gs.x2 = p[0] & 1023;
        gs.y2 = (p[0] >> 10) & 511;
        return 1;
    case 0xE5:
        gs.ox = sx11(p[0]);
        gs.oy = sx11(p[0] >> 11);
        return 1;
    case 0xE6:
        gs.set_mask = p[0] & 1;
        gs.check_mask = (p[0] >> 1) & 1;
        return 1;
    }
    if (cmd >= 0x80 && cmd < 0xA0) {
        if (n < 4) return 0;
        copy(p[1], p[2], p[3]);
        return 4;
    }
    if (cmd >= 0xA0 && cmd < 0xC0) {                         /* CPU -> VRAM inside a packet */
        if (n < 3) return 0;
        int x = p[1] & 1023,
            y = (p[1] >> 16) & 511,
            w = p[2] & 0xFFFF,
            h = p[2] >> 16,
            i = 0;
        const u16 *s = (const u16 *)(p + 3);
        int avail = (n - 3) * 2;
        if (w && h) tex_patch_pre(x, y, w, h);
        for (int j = 0; j < h; j++)
            for (int q = 0; q < w; q++, i++)
                if (i < avail) vram[(y + j) & 511][(x + q) & 1023] = s[i];
        if (w && h && port_texpack_on) port_texpack_write(x, y, w, h, 0);
        if (w && h) be->vram_written(x, y, w, h);
        if (w && h && hfr_rec) hfr_upload(x, y, w, h, 0);
        if (w && h) prompt_upload(x, y, w, h);
        return n;
    }
    if (cmd >= 0xC0 && cmd < 0xE0) return n;                 /* VRAM -> CPU: nothing to do */
    if (cmd >= 0xE7 || (cmd >= 0x03 && cmd < 0x1F)) return 1; /* E7-FF, 03-1E: the GPU ignores them (one word) */
    if (unknown_cmds++ < 20) port_printf("[gpu] unknown GP0 command %02x (frame %d)\n", cmd, port_frame);
    /* the rest of the packet is dropped, no state is touched */
    return 0;
}

/* Runs the GPU commands of one packet. */
static void packet(const u32 *p, int n) {
    while (n > 0) {
        ws_begin();
        int used = gp0(p, n);
        ws_end();
        if (used <= 0) break;
        p += used;
        n -= used;
    }
}

/* --tomba3d (runtime/tomba3d.c), at its marker in the ordering table: its texture and palettes go into the VRAM words
   (0, 0) .. (63, 98) for the time its triangles take, and what was there comes back.  OpenGL has it in a texture of its
   own instead and leaves VRAM alone (gpu_gl.c port_gl_model_texture says why; PORT_T3D_VRAM=1: the VRAM way, to compare
   on a PC) */
static int t3d_own_texture(void) {
    static int own = -1;
    if (own < 0) {
        const char *e = getenv("PORT_T3D_VRAM");
        own = !(e && *e == '1');
    }
    return own && be == &port_gpu_gl;
}
/* Draws a list of 3D model triangles with their own texture. */
static void t3d_tris(const PortT3dTri *t, int n, const unsigned short *tx, int h) {
    extern int port_internal_res;
    static u16 was[PORT_PIG_H > PORT_T3D_H ? PORT_PIG_H : PORT_T3D_H][PORT_T3D_W];
    int lean = poly_lean, semi_mode = gs.abr;
    int px = tpg.tx, py = tpg.ty, pd = tpg.tp;
    t3d_rep = t3d_own_texture() ? port_gl_model_texture(tx, h) : 0;
    if (!t3d_rep) {
        be->vram_read(0, 0, PORT_T3D_W, h);
        for (int j = 0; j < h; j++) memcpy(was[j], &vram[j][0], sizeof was[j]);
        t3d_swap = 1;
        vram_write_rect(0, 0, PORT_T3D_W, h, tx);
    }
    poly_lean = 0;
    for (int i = 0; i < n; i++, t++) {
        u32 q[9];
        float fr[3][2];
        for (int k = 0; k < 3; k++) {
            float up = port_internal_res <= 1 ? 1024.5f : 1024.0f;   /* (positive: a cast is a floor) */
            int x = (int)(t->x[k] + up) - 1024, y = (int)(t->y[k] + up) - 1024;
            fr[k][0] = t->x[k] - (float)x;
            fr[k][1] = t->y[k] - (float)y;
            q[3 * k] = t->rgb[k][0] | t->rgb[k][1] << 8 | t->rgb[k][2] << 16;
            q[3 * k + 1] = (u32)(u16)y << 16 | (u16)x;
            q[3 * k + 2] = t->uv[k][0] | t->uv[k][1] << 8;
        }
        q[0] |= 0x34000000;
        q[2] |= (u32)t->clut << 22;             /* CLUT (0, row), page (0, 0) of 4 bits */
        t3d_frac = fr;
        packet(q, 9);
    }
    t3d_frac = 0;
    poly_lean = lean;
    if (!t3d_rep) vram_write_rect(0, 0, PORT_T3D_W, h, &was[0][0]);
    t3d_rep = 0;
    t3d_swap = 0;
    tpg.tx = px;
    tpg.ty = py;
    tpg.tp = pd;
    gs.abr = semi_mode;
}
/* the sprite's palette is about to be read from vram[]: from the GPU only when it has drawn over it (a palette fade) */
static void sprite_clut_read(int cx, int cy) {
    if (!t3d_own_texture() || !port_gl_mirror_fresh(cx, cy, 16, 1)) be->vram_read(cx, cy, 16, 1);
}
/* --tomba3d: painted with the colours of the two palettes the sprite has at this moment (the trousers he wears) */
static void port_t3d_draw(unsigned list) {
    unsigned clut[2];
    const u16 *pal[2];
    int n;
    const PortT3dTri *t = port_tomba3d_list(list, &n, clut);
    if (!t || !n) return;
    for (int i = 0; i < 2; i++) {
        int cx = (int)(clut[i] & 63) * 16, cy = (int)(clut[i] >> 6 & 511);
        sprite_clut_read(cx, cy);
        pal[i] = &vram[cy][cx];
    }
    t3d_tris(t, n, port_tomba3d_texture(pal[0], pal[1]), PORT_T3D_H);
}
/* --pigs3d: painted with the colours of the palette the pig's sprite has at this moment */
static void port_pig_draw(unsigned list) {
    unsigned clut;
    int n;
    const PortT3dTri *t = port_pigs3d_list(list, &n, &clut);
    if (!t || !n) return;
    int cx = (int)(clut & 63) * 16, cy = (int)(clut >> 6 & 511);
    sprite_clut_read(cx, cy);
    t3d_spun = port_pigs3d_spun(list);
    t3d_tris(t, n, port_pigs3d_texture(list, &vram[cy][cx]), PORT_PIG_H);
    t3d_spun = 0;
}

/* --birds3d: the same */
static void port_bird_draw(unsigned list) {
    unsigned clut;
    int n;
    const PortT3dTri *t = port_birds3d_list(list, &n, &clut);
    if (!t || !n) return;
    int cx = (int)(clut & 63) * 16, cy = (int)(clut >> 6 & 511);
    sprite_clut_read(cx, cy);
    t3d_spun = port_birds3d_spun(list);
    int rows;
    const u16 *tx = port_birds3d_texture(list, &vram[cy][cx], &rows);
    t3d_tris(t, n, tx, rows);
    t3d_spun = 0;
}

/* --tomba3d's weapons (runtime/weapons3d.c) */
static void port_weapon_draw(unsigned list) {
    const unsigned short *tx;
    int n;
    const PortT3dTri *t = port_weapon3d_list(list, &n, &tx);
    if (!t || !n) return;
    t3d_spun = port_weapon3d_spun(list);
    t3d_tris(t, n, tx, PORT_WPN_H);
    t3d_spun = 0;
}

/* ------------------------------------------------------------------ libgpu API */
/* retail consoles: 1 MB VRAM GPU */
int GetGraphType(void) { return 0; }
/* Psy-Q libgpu: debug level (always 0). */
int GetGraphDebug(void) { return 0; }
/* Psy-Q libgpu: messages of the library. Not used here. */
int SetGraphDebug(int l) { return 0; }
/* Psy-Q libgpu: resets the GPU. Not needed here. */
int ResetGraph(int mode) { return 0; }
static int disp_mask;
/* Psy-Q libgpu: turns the picture on or off. */
void SetDispMask(int m) { disp_mask = m; }
/* Psy-Q libgpu: waits for the drawing. Here it is always done. */
int DrawSync(int mode) {
    port_trace("DrawSync", mode);
    return 0;
}
/* Psy-Q libgpu: function to call when the drawing ends. Not used here. */
void *DrawSyncCallback(void *f) { return 0; }

/* DRAWENV: RECT clip; s16 ofs[2]; RECT tw; u16 tpage; u8 dtd, dfe, isbg, r0, g0, b0; DR_ENV dr_env (cur_drawenv
   above) */
void *PutDrawEnv(void *env) {
    u8 *e = env;
    RECT *clip = (RECT *)e,
          *tw = (RECT *)(e + 12);
    s16 *ofs = (s16 *)(e + 8);
    memcpy(cur_drawenv, env, sizeof cur_drawenv);
    gs.x1 = clip->x < 0 ? 0 : clip->x;
    gs.y1 = clip->y < 0 ? 0 : clip->y;
    gs.x2 = clip->x + clip->w - 1;
    gs.y2 = clip->y + clip->h - 1;
    if (gs.x2 > 1023) gs.x2 = 1023;
    if (gs.y2 > 511) gs.y2 = 511;
    gs.ox = ofs[0];
    gs.oy = ofs[1];
    gs.twmx = (-tw->w & 0xFF) >> 3;
    gs.twmy = (-tw->h & 0xFF) >> 3;
    gs.twox = (tw->x >> 3) & 31;
    gs.twoy = (tw->y >> 3) & 31;
    if (!tw->w) gs.twmx = 0;
    if (!tw->h) gs.twmy = 0;
    set_drawmode((*(u16 *)(e + 20) & 0x9FF) | (e[22] ? 0x200 : 0) | (e[23] ? 0x400 : 0));
    if (e[24] && gs.x2 >= gs.x1 && gs.y2 >= gs.y1) /* isbg: clear the drawing area */
    {
        u16 bg = rgb24to15((u32)e[25] | ((u32)e[26] << 8) | ((u32)e[27] << 16));
        be->fill(gs.x1, gs.y1, gs.x2 - gs.x1 + 1, gs.y2 - gs.y1 + 1, bg);
        if (hfr_rec) hfr_fill(gs.x1, gs.y1, gs.x2 - gs.x1 + 1, gs.y2 - gs.y1 + 1, bg, 0);
        /* (a frame that will not be drawn: the wide plane keeps what it shows; the clear was a change of target in
           every skipped table on a 3DS) */
        if (!(port_frameskip && port_skip_draw)) ws_fill(gs.x1, gs.y1, gs.x2 - gs.x1 + 1, gs.y2 - gs.y1 + 1, bg);
    }
    return env;
}
/* Psy-Q libgpu: gives the current drawing settings. */
void *GetDrawEnv(void *env) {
    memcpy(env, cur_drawenv, sizeof cur_drawenv);
    return env;
}
/* Psy-Q libgpu: sets the part of VRAM that is shown. */
void *PutDispEnv(void *env) {
    memcpy(cur_dispenv, env, sizeof cur_dispenv);
    if (port_widescreen) ws_note_disp(((RECT *)env)->x & 1023);
    return env;
}
/* Psy-Q libgpu: gives the current display settings. */
void *GetDispEnv(void *env) {
    memcpy(env, cur_dispenv, sizeof cur_dispenv);
    return env;
}

/* --patch-tex FILE (mods: button prompts, docs/PORT.md "Mods"; Spanish redraws, tools/gfx_es): VRAM rects re-applied
   after every LoadImage that overlaps them, so a texture the game uploads (a font/HUD page) shows our pixels instead.
   Repeatable (up to 4 files).  File: "TBTX", u32 count, then per entry u16 x, y, w, h (VRAM words) followed by w*h u16
   words. "TBTK" (tools/gfx_es redraws): each entry also has u16 kx, ky, kw, kh and u32 hash after x, y, w, h: a key
   rect inside the original graphic the redraw replaces and the FNV-1a (bytes, row by row) of its original texels.  Such
   a rect is not tied to uploads: it is written only while it is being drawn, i.e. when port_tex_patch_has() (asked by
   the fixes.txt rule that draws the redraw) finds the key in VRAM holding exactly the original texels (the owning page
   is resident).  What it covered is saved first and put back as soon as the game writes over the rect or the key, or
   the rule stops asking (a few frames after the screen ends), so the screens that share that VRAM (the title...) never
   see our pixels. */
const char *port_patch_tex_path;
const char *port_patch_tex_paths[4];
int port_patch_tex_count;
static struct {
    u16 x, y, w, h, kx, ky, kw, kh;
    u32 khash;
    u8 keyed, resident;
    int used;
    const u16 *data;
    u16 *saved;
} tex_patches[64];
static int n_tex_patches, tex_patch_loaded, tex_patch_resident;
static u8 tex_patch_buf[512 * 1024];
static u32 tex_patch_used;
/* port_gfx_es_load (shims/gfx_es.c, --lang 1-8): the language's redraws built in memory, a TBTK image loaded after the
   --patch-tex files; a rect a file already provides (same x, y: the launcher's tools/gfx_es output) is left to it */
static const u8 *tex_patch_mem;
static unsigned tex_patch_mem_n;
static const char *tex_patch_mem_name;
/* Adds a texture patch that is already in memory. */
int port_tex_patch_add_mem(const char *name, unsigned char *buf, unsigned n) {
    if (tex_patch_mem || tex_patch_loaded) return -1;
    tex_patch_mem = buf;
    tex_patch_mem_n = n;
    tex_patch_mem_name = name;
    return 0;
}
/* the texels (w x h VRAM words) a loaded pack has for the rect at (x, y), 0 when none has it (runtime/stats_text.c) */
const u16 *port_tex_patch_data(int x, int y, int w, int h) {
    for (int i = 0; i < n_tex_patches; i++)
        if (tex_patches[i].x == x && tex_patches[i].y == y && tex_patches[i].w == w && tex_patches[i].h == h)
            return tex_patches[i].data;
    return 0;
}
static void tex_patch_parse(const char *path, const u8 *buf, int n, int skip_known);
/* Loads a texture patch file. */
static void tex_patch_load_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        port_printf("[gpu] cannot open %s\n", path);
        return;
    }
    u8 *buf = tex_patch_buf + tex_patch_used;
    int n = (int)fread(buf, 1, sizeof tex_patch_buf - tex_patch_used, f);
    fclose(f);
    tex_patch_parse(path, buf, n, 0);
}
/* Reads the pictures of a texture patch into the list. */
static void tex_patch_parse(const char *path, const u8 *buf, int n, int skip_known) {
    int before = n_tex_patches,
        skipped = 0;
    int keyed = n >= 8 && !memcmp(buf, "TBTK", 4);
    if (n < 8 || (!keyed && memcmp(buf, "TBTX", 4))) {
        port_printf("[gpu] %s: not a TBTX file\n", path);
        return;
    }
    u32 count,
        off = 8,
        hdr = keyed ? 20 : 8;
    memcpy(&count, buf + 4, 4);
    for (u32 i = 0; i < count && n_tex_patches < 64; i++) {
        if (off + hdr > (u32)n) break;
        u16 h[8];
        u32 kh = 0;
        memcpy(h, buf + off, keyed ? 16 : 8);
        if (keyed) memcpy(&kh, buf + off + 16, 4);
        u32 bytes = (u32)h[2] * h[3] * 2;
        if (off + hdr + bytes > (u32)n) break;
        if (skip_known) {
            int known = 0;
            for (int j = 0; j < n_tex_patches; j++) if (tex_patches[j].x == h[0] && tex_patches[j].y == h[1]) known = 1;
            if (known) {
                skipped++;
                off += hdr + bytes;
                continue;
            }
        }
        if (keyed && !(tex_patches[n_tex_patches].saved = (u16 *)malloc(bytes ? bytes : 1))) break;
        tex_patches[n_tex_patches].x = h[0];
        tex_patches[n_tex_patches].y = h[1];
        tex_patches[n_tex_patches].w = h[2];
        tex_patches[n_tex_patches].h = h[3];
        tex_patches[n_tex_patches].keyed = (u8)keyed;
        if (keyed) {
            tex_patches[n_tex_patches].kx = h[4];
            tex_patches[n_tex_patches].ky = h[5];
            tex_patches[n_tex_patches].kw = h[6];
            tex_patches[n_tex_patches].kh = h[7];
            tex_patches[n_tex_patches].khash = kh;
        }
        tex_patches[n_tex_patches].data = (const u16 *)(buf + off + hdr);
        n_tex_patches++;
        off += hdr + bytes;
    }
    if (buf == tex_patch_buf + tex_patch_used) tex_patch_used += (off + 3) & ~3u;
    if (skipped)
        port_printf("[gpu] %s: %d texture patches (%d left to --patch-tex)\n", path, n_tex_patches - before, skipped);
    else port_printf("[gpu] %s: %d texture patches\n", path, n_tex_patches - before);
}
/* Loads every texture patch that was asked for. */
static void tex_patch_load(void) {
    tex_patch_loaded = 1;
    for (int i = 0; i < port_patch_tex_count; i++) tex_patch_load_file(port_patch_tex_paths[i]);
    if (tex_patch_mem) tex_patch_parse(tex_patch_mem_name, tex_patch_mem, (int)tex_patch_mem_n, 1);
}
/* Tells whether two rectangles overlap. */
static int rect_overlap(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh) {
    return !(ax >= bx + bw || ax + aw <= bx || ay >= by + bh || ay + ah <= by);
}
/* a keyed rect goes: what it covered comes back */
static void tex_patch_evict(int i) {
    tex_patches[i].resident = 0;
    tex_patch_resident--;
    vram_write_rect(tex_patches[i].x, tex_patches[i].y, tex_patches[i].w, tex_patches[i].h, tex_patches[i].saved);
}
/* the size in 4bpp pixels and rows of the --patch-tex rect that starts at VRAM word (x, y); 0 when there is none */
int port_tex_patch_size(int x, int y, int *w, int *h) {
    for (int i = 0; i < n_tex_patches; i++)
        if (tex_patches[i].x == x && tex_patches[i].y == y) {
            *w = tex_patches[i].w * 4;
            *h = tex_patches[i].h;
            return 1;
        }
    return 0;
}
/* 1 when a --patch-tex rect starting at VRAM word (x, y) is loaded and in VRAM: port/fixes.txt rules that draw a
   redrawn sprite ask it every frame they draw it, so the game keeps the original sprite otherwise.  A keyed rect is put
   in VRAM here, only while its key holds the original texels. */
int port_tex_patch_has(int x, int y) {
    if (!port_patch_tex_count && !tex_patch_mem) return 0;
    if (!tex_patch_loaded) tex_patch_load();
    for (int i = 0; i < n_tex_patches; i++) {
        if (tex_patches[i].x != x || tex_patches[i].y != y) continue;
        if (!tex_patches[i].keyed) return 1;
        if (!tex_patches[i].resident) {
            int kx = tex_patches[i].kx,
                ky = tex_patches[i].ky,
                kw = tex_patches[i].kw,
                kh = tex_patches[i].kh;
            int px = tex_patches[i].x,
                py = tex_patches[i].y,
                pw = tex_patches[i].w,
                ph = tex_patches[i].h;
            u32 hh = 2166136261u;
            be->vram_read(kx, ky, kw, kh);
            for (int j = 0; j < kh; j++) for (int q = 0; q < kw; q++) {
                u16 v = vram[(ky + j) & 511][(kx + q) & 1023];
                hh = (hh ^ (v & 255)) * 16777619u;
                hh = (hh ^ (v >> 8)) * 16777619u;
            }
            if (hh != tex_patches[i].khash) return 0;                /* the original graphic's page is not in VRAM */
            be->vram_read(px, py, pw, ph);
            for (int j = 0; j < ph; j++)
                for (int q = 0; q < pw; q++) tex_patches[i].saved[j * pw + q] = vram[(py + j) & 511][(px + q) & 1023];
            vram_write_rect(px, py, pw, ph, tex_patches[i].data);
            tex_patches[i].resident = 1;
            tex_patch_resident++;
        }
        tex_patches[i].used = port_frame;
        return 1;
    }
    return 0;
}
/* before the game writes VRAM (x, y, w, h) (LoadImage, fill, copy, GP0 upload): a keyed rect it touches (or whose key
   it touches) goes first, so the game's pixels land on what was there */
static void tex_patch_pre(int x, int y, int w, int h) {
    if (!tex_patch_resident) return;
    for (int i = 0; i < n_tex_patches; i++)
        if (tex_patches[i].resident
            && (rect_overlap(x, y, w, h, tex_patches[i].x, tex_patches[i].y, tex_patches[i].w, tex_patches[i].h)
                || rect_overlap(x, y, w, h, tex_patches[i].kx, tex_patches[i].ky, tex_patches[i].kw,
                                tex_patches[i].kh)))
            tex_patch_evict(i);
}
/* DrawOTag: keyed rects no rule has drawn for a few frames go (the screen that showed them is over) */
static void tex_patch_idle(void) {
    if (!tex_patch_resident) return;
    for (int i = 0; i < n_tex_patches; i++)
        if (tex_patches[i].resident && port_frame - tex_patches[i].used > 2) tex_patch_evict(i);
}
/* after LoadImage: plain TBTX rects are re-applied over any upload that touches them */
static void tex_patch_apply(int x, int y, int w, int h) {
    if (!port_patch_tex_count && !tex_patch_mem) return;
    if (!tex_patch_loaded) tex_patch_load();
    for (int i = 0; i < n_tex_patches; i++) {
        int px = tex_patches[i].x,
            py = tex_patches[i].y,
            pw = tex_patches[i].w,
            ph = tex_patches[i].h;
        if (!tex_patches[i].keyed && rect_overlap(x, y, w, h, px, py, pw, ph))
            vram_write_rect(px, py, pw, ph, tex_patches[i].data);
    }
}
/* --widescreen: set while an area's block hook runs again for the side strips (main0_handwritten.c) */
int port_ws_dry;
/* Psy-Q libgpu: copies pixels from memory to VRAM. */
int LoadImage(RECT *r, u32 *p) {
    if (r->w <= 0 || r->h <= 0 || port_ws_dry) return 0;
    tex_patch_pre(r->x, r->y, r->w, r->h);
    vram_write_rect(r->x, r->y, r->w, r->h, (const u16 *)p);
    tex_patch_apply(r->x, r->y, r->w, r->h);
    prompt_upload(r->x, r->y, r->w, r->h);
    return 0;
}
/* Psy-Q libgpu: copies pixels from VRAM to memory. */
int StoreImage(RECT *r, u32 *p) {
    u16 *d = (u16 *)p;
    if (r->w <= 0 || r->h <= 0) return 0;
    be->vram_read(r->x, r->y, r->w, r->h);
    for (int j = 0; j < r->h; j++) for (int i = 0; i < r->w; i++) *d++ = vram[(r->y + j) & 511][(r->x + i) & 1023];
    return 0;
}
/* libgpu LoadClut / LoadClut2: upload a 256- / 16-entry CLUT row and return its CLUT id (GetClut) */
u16 LoadClut(u32 *clut, int x, int y) {
    RECT r;
    r.x = x;
    r.y = y;
    r.w = 256;
    r.h = 1;
    LoadImage(&r, clut);
    return (u16)((y << 6) | ((x >> 4) & 0x3F));
}
/* Psy-Q libgpu: loads a palette of 16 colours. Returns its number. */
u16 LoadClut2(u32 *clut, int x, int y) {
    RECT r;
    r.x = x;
    r.y = y;
    r.w = 16;
    r.h = 1;
    LoadImage(&r, clut);
    return (u16)((y << 6) | ((x >> 4) & 0x3F));
}
/* Psy-Q libgpu: copies a rectangle inside VRAM. */
int MoveImage(RECT *r, int x, int y) {
    if (r->w <= 0 || r->h <= 0 || port_ws_dry) return 0;
    tex_patch_pre(x & 1023, y & 511, r->w, r->h);
    if (port_texpack_on) port_texpack_copy(r->x & 1023, r->y & 511, x & 1023, y & 511, r->w, r->h);
    be->copy(r->x & 1023, r->y & 511, x & 1023, y & 511, r->w, r->h);
    if (hfr_rec) hfr_copy(r->x & 1023, r->y & 511, x & 1023, y & 511, r->w, r->h);
    return 0;
}
/* Psy-Q libgpu: fills a rectangle of VRAM with a colour. */
int ClearImage(RECT *r, u8 R, u8 G, u8 B) {
    u16 c = (R >> 3) | ((G >> 3) << 5) | ((B >> 3) << 10);
    if (r->w <= 0 || r->h <= 0) return 0;
    tex_patch_pre(r->x & 1023, r->y & 511, r->w, r->h);
    if (port_texpack_on) port_texpack_write(r->x & 1023, r->y & 511, r->w, r->h, 0);
    be->fill(r->x & 1023, r->y & 511, r->w, r->h, c);
    if (hfr_rec) hfr_fill(r->x & 1023, r->y & 511, r->w, r->h, c, 0);
    ws_fill(r->x & 1023, r->y & 511, r->w, r->h, c);
    return 0;
}
/* Psy-Q libgpu: fills a rectangle of VRAM with a colour. */
int ClearImage2(RECT *r, u8 R, u8 G, u8 B) { return ClearImage(r, R, G, B); }
/* Psy-Q libgpu: empties a drawing list that is drawn from the end to the start. */
u32 *ClearOTagR(u32 *ot, int n) {
    /* port_otlink: below 16 MB (port_prelude.h) */
    for (int i = n - 1; i > 0; i--) ot[i] = (u32)&ot[i - 1] & 0xFFFFFF;
    ot[0] = 0xFFFFFF;
    return ot;
}
/* Psy-Q libgpu: empties a drawing list that is drawn from the start to the end. */
u32 *ClearOTag(u32 *ot, int n) {
    for (int i = 0; i < n - 1; i++) ot[i] = (u32)&ot[i + 1] & 0xFFFFFF;
    ot[n - 1] = 0xFFFFFF;
    return ot;
}
int port_dump_packets;   /* --dump-packets FRAME: print every GP0 packet drawn in that vblank */
/* GPU DMA linked-list walk: every node is (len << 24 | next), followed by len GP0 words */
/* the rows of the Small Strange Room (AREA02 s5) that the game's bars hide, written into the 320-column frame just
   before its picture (ws_backdrop's own rows for the picture's columns; the side strips are not shown) */
static void ws_fill43(const Vtx *a, int w, int h, int u, int v, const GpuTex *t) {
    extern const unsigned short *port_ws_backdrop(const unsigned short *, int, int, int, int, int, int, int, int, int,
                                                  int, int, int, int *);
    extern const unsigned short *port_ws_band;
    extern int port_ws_band_dy, port_ws_band_h, port_ws_band_dy2, port_ws_band_h2, port_ws_bars_off;
    const u16 *g = (const u16 *)port_ram_ptr(PORT_A_GAME);
    /* (the pad of the zoom out when it is set up but off: the same strips serve when it is turned on) */
    int P = port_ws_cull > 0 ? port_ws_cull : 53;
    if (!g || g[0] != 2 || g[1] != 5 || gs.x2 - gs.x1 + 1 != 320 || gs.y2 - gs.y1 + 1 != 256) return;
    if (!port_ws_backdrop(&vram[0][0], P, a->x - gs.ox, a->y - gs.oy, w, h, u, v, t->tx, t->ty, t->depth, t->cx, t->cy,
                          &h) || !port_ws_band || !port_ws_bars_off)
        return;
    for (int part = 0; part < 2; part++) {
        const unsigned short *b = port_ws_band + (part ? (size_t)port_ws_band_h * 320 : 0);
        int y = a->y + (part ? port_ws_band_dy2 : port_ws_band_dy), n = part ? port_ws_band_h2 : port_ws_band_h;
        if (y < gs.y1) { b += (size_t)(gs.y1 - y) * 320; n -= gs.y1 - y; y = gs.y1; }
        if (y + n > gs.y2 + 1) n = gs.y2 + 1 - y;
        if (n > 0) vram_write_rect(gs.x1, y, 320, n, b);
    }
    ws_fill43_frame = port_frame;
}
/* time spent walking + rasterizing ordering tables (the fps line, shims/psyq.c) */
unsigned long long port_prof_draw_us;
/* --widescreen: the side strips of a pre-rendered room picture (runtime/ws_backdrop.c), filled into the wide copy
   just before the game draws the picture's left sprite (drawn first, so everything else stays on top) */
static void ws_backdrop(const Vtx *a, int w, int h, int u, int v, const GpuTex *t) {
    extern const unsigned short *port_ws_backdrop(const unsigned short *, int, int, int, int, int, int, int, int, int,
                                                  int, int, int, int *);
    int P = port_widescreen,
        fx = a->x - gs.ox - ws_dx,
        fy = a->y - gs.oy + WSS,
        bx = ws_base(ws_ax),
        y = a->y;
    /* h: the strips' rows */
    const unsigned short *s =
        port_ws_backdrop(&vram[0][0], P, fx, fy, w, h, u, v, t->tx, t->ty, t->depth, t->cx, t->cy, &h);
    /* (a picture taller than the frame: its rows on it) */
    {
        extern int port_ws_backdrop_dy;
        y += port_ws_backdrop_dy;
    }
    /* (1: the left strip, 2: the right one; a picture with one end to fill) */
    extern int port_ws_backdrop_side;
    int sd = port_ws_backdrop_side;
    /* a picture taller than the drawing area (the 256-row pictures on a 224-line build start above it): only the
       rows inside it, as the game's own sprite is clipped */
    if (s && y < gs.y1) { s += (size_t)(gs.y1 - y) * 2 * P; h -= gs.y1 - y; y = gs.y1; }
    if (s && y + h > gs.y2 + 1) h = gs.y2 + 1 - y;
    if (!s || h <= 0 || y < 0 || y + h > 512 || bx + 320 + 2 * P > WS_STRIDE) return;
    ws_ov_frame = port_frame;
    ws_ov_bx = bx;
    ws_ov_y = y;
    ws_ov_h = h;
    {
        extern int port_ws_backdrop_dy;
        ws_ov_dy = port_ws_backdrop_dy < 0 ? a->y - y : 0;
    }
    {   /* (a room whose picture has the rows the bars hide: the bars go wherever its strips are) */
        extern int port_ws_bars_off;
        ws_ov_bars = port_ws_bars_off;
    }
    ws_ov_sd = sd;
    for (int j = 0; j < h; j++) {
        if (sd & 1) memcpy(&wvram[y + j][bx], s + (size_t)j * 2 * P, (size_t)P * 2);
        if (sd & 2) memcpy(&wvram[y + j][bx + P + 320], s + (size_t)j * 2 * P + P, (size_t)P * 2);
    }
    if (be->ws_upload) {
        if (sd & 1) be->ws_upload(bx, y, P, h, &wvram[y][bx], WS_STRIDE);
        if (sd & 2) be->ws_upload(bx + P + 320, y, P, h, &wvram[y][bx + P + 320], WS_STRIDE);
    }
    if (hfr_rec) {
        if (sd & 1) hfr_upload(bx, y, P, h, 1);
        if (sd & 2) hfr_upload(bx + P + 320, y, P, h, 1);
    }
    {   /* --zoom-out: the rows under (over) the picture that the room's generator made for its own 320 columns; a
           room with both gives the rows under it after the ones over it (port_ws_band_h2 rows, at port_ws_band_dy2) */
        extern const unsigned short *port_ws_band;
        extern int port_ws_band_dy, port_ws_band_h, port_ws_band_dy2, port_ws_band_h2;
        for (int part = 0; part < 2; part++) {
            const unsigned short *b = port_ws_band ? port_ws_band + (part ? (size_t)port_ws_band_h * 320 : 0) : 0;
            int by = a->y + (part ? port_ws_band_dy2 : port_ws_band_dy), bh = part ? port_ws_band_h2 : port_ws_band_h;
            if (b && by < gs.y1) { b += (size_t)(gs.y1 - by) * 320; bh -= gs.y1 - by; by = gs.y1; }
            if (b && by + bh > gs.y2 + 1) bh = gs.y2 + 1 - by;
            if (b && bh > 0 && by >= 0 && by + bh <= 512) {
                if (part) {
                    ws_band_clip = port_ws_band_dy2;
                    ws_under_frame = port_frame;
                    ws_under_y = by;
                }
                for (int j = 0; j < bh; j++) memcpy(&wvram[by + j][bx + P], b + (size_t)j * 320, 320 * 2);
                if (be->ws_upload) be->ws_upload(bx + P, by, 320, bh, &wvram[by][bx + P], WS_STRIDE);
                if (hfr_rec) hfr_upload(bx + P, by, 320, bh, 1);
            }
        }
    }
    /* (the picture's texels done again: its right sprite comes first in the game's list in AREA18 s2, so they go
       on now; were it to come later, drawPrim's call after that sprite lays them) */
    ws_backdrop_patch(256, 0, 0, 64);
}
/* The strips' texels that stand in front of the actors (runtime/ws_backdrop.c port_ws_backdrop_over), drawn when
   the game draws the first of the room's front pieces: runs of one colour as flat rectangles, so both renderers and
   the --fps replays take them as any other primitive. */
static void ws_backdrop_over(int tx, int u, int v) {
    extern const unsigned short *port_ws_backdrop_over(int, int, int, int);
    extern const unsigned short *port_ws_backdrop_fix(int, int, int, int *, int *);
    int P = port_widescreen,
        fx = 0,
        fw = 0;
    const unsigned short *s;
    /* (the texels are the picture's rows: with rows laid over it they start ws_ov_dy further down, 224 of them) */
    int oy = ws_ov_y + ws_ov_dy,
        oh = ws_ov_dy > 0 ? (ws_ov_h - ws_ov_dy < 224 ? ws_ov_h - ws_ov_dy : 224) : ws_ov_h;
    if (ws_ov_frame != port_frame) return;
    if ((s = port_ws_backdrop_fix(tx, u, v, &fx, &fw)))    /* (texels of the picture itself: AREA11 s1) */
        for (int j = 0; j < oh; j++)
            for (int i = 0; i < fw; i++) {
                u16 q = s[j * fw + i];
                u32 c = (u32)(q & 31) << 3 | (u32)((q >> 5) & 31) << 11 | (u32)((q >> 10) & 31) << 19;
                if (!q) continue;
                be->rect(ws_ov_bx + P + fx + i, oy + j, 1, 1, c, 0, 0, 0, 0, 1);
                if (hfr_rec) hfr_rect(ws_ov_bx + P + fx + i, oy + j, 1, 1, c, 0, 0, 0, 0, 1);
            }
    if (!(s = port_ws_backdrop_over(P, tx, u, v))) return;
    for (int side = 0; side < 2; side++) {
        if (!(ws_ov_sd >> side & 1)) continue;
        for (int j = 0; j < oh; j++) {
            const unsigned short *r = s + (size_t)j * 2 * P + (side ? P : 0);
            for (int i = 0; i < P; ) {
                int k = i + 1;
                u32 c;
                if (!r[i]) {
                    i++;
                    continue;
                }
                while (k < P && r[k] == r[i]) k++;
                c = (u32)(r[i] & 31) << 3 | (u32)((r[i] >> 5) & 31) << 11 | (u32)((r[i] >> 10) & 31) << 19;
                be->rect(ws_ov_bx + (side ? P + 320 : 0) + i, oy + j, k - i, 1, c, 0, 0, 0, 0, 1);
                if (hfr_rec) hfr_rect(ws_ov_bx + (side ? P + 320 : 0) + i, oy + j, k - i, 1, c, 0, 0, 0, 0, 1);
                i = k;
            }
        }
    }
}
/* Texels of the room's picture done again over it while its strips are shown (runtime/ws_backdrop.c
   port_ws_backdrop_patch), right after the game's own sprite of that part: flat 1 x 1 rectangles, as above. */
static void ws_backdrop_patch(int tx, int u, int v, int w) {
    extern const unsigned short *port_ws_backdrop_patch(int, int, int, int, int *, int *, int *, int *);
    int P = port_widescreen, px, py, pw, ph;
    const unsigned short *s = port_ws_backdrop_patch(tx, u, v, w, &px, &py, &pw, &ph);
    if (!s) return;
    py += ws_ov_dy;
    for (int j = 0; j < ph && py + j < ws_ov_h; j++)
        for (int i = 0; i < pw; i++) {
            u16 q = s[j * pw + i];
            u32 c = (u32)(q & 31) << 3 | (u32)((q >> 5) & 31) << 11 | (u32)((q >> 10) & 31) << 19;
            if (!q) continue;
            be->rect(ws_ov_bx + P + px + i, ws_ov_y + py + j, 1, 1, c, 0, 0, 0, 0, 1);
            if (hfr_rec) hfr_rect(ws_ov_bx + P + px + i, ws_ov_y + py + j, 1, 1, c, 0, 0, 0, 0, 1);
        }
}
/* The title's wide background (runtime/titlebg.c): while the title screen's background is in this list, fill the wide
   copy of the buffer with the landscape's generated margins (or the user's wide picture, --title-bg FILE) first (the
   game then draws its own 4:3 background, logo and text over it) */
static void ws_title_bg(u32 *ot) {
    extern void *port_title_bg_take(void);
    extern void port_title_bg_done(void);
    extern const unsigned short *port_title_bg_pixels(const unsigned short *vr, int w, int h, int pad);
    void *m = port_title_bg_take();
    u32 *p = ot;
    const unsigned short *px;
    int n = 0,
        w, h, bx, by;
    if (!m || !ws_area()) return;
    for (;;) {
        if (p == m) break;
        if ((*p & 0xFFFFFF) == 0xFFFFFF || ++n > 200000) return;
        p = (u32 *)(*p & 0xFFFFFF);
    }
    port_title_bg_done();
    w = 320 + 2 * port_widescreen;
    h = gs.y2 - gs.y1 + 1;
    bx = ws_base(gs.x1);
    by = gs.y1 - WSS;   /* (--zoom-out: the wide plane's rows, also while the zoom is off) */
    if (by < 0 || by + h > 512 || !(px = port_title_bg_pixels(&vram[0][0], w, h, port_widescreen))) return;
    for (int j = 0; j < h; j++) memcpy(&wvram[by + j][bx], px + (size_t)j * w, (size_t)w * 2);
    if (be->ws_upload) be->ws_upload(bx, by, w, h, &wvram[by][bx], WS_STRIDE);
    if (hfr_rec) hfr_upload(bx, by, w, h, 1);
}
/* --second-screen side map (runtime/panel_side.inc): when the panel asks, the frame as it stands once the far
   background (ordering table slots 0..99, drawn first: the area overlay's sky / scenery) is done, before the room;
   read back from the drawing area and handed to the panel.  Off: one flag test per ordering table. */
int port_panel_sky_req;
/* Gives the second screen's panel the sky's picture. */
static void sky_grab(void) {
    extern void port_panel_sky_take(const unsigned short *vr, int x, int y, int w, int h);
    int w = gs.x2 - gs.x1 + 1,
        h = gs.y2 - gs.y1 + 1;
    port_panel_sky_req = 0;
    if (w < 256 || w > 1024 || h < 200 || h > 512) return;
    ws_sync_down();
    be->vram_read(gs.x1, gs.y1, w, h);
    port_panel_sky_take(&vram[0][0], gs.x1, gs.y1, w, h);
}
/* --frameskip (the 3DS's default: an Old 3DS cannot draw 60 frames a second): when the game is behind its clock
   (shims/psyq.c port_vblank sets port_skip_draw, at most three frames in a row) an ordering table's primitives are not
   drawn, only its environment / image packets taken; the buffer it would have filled is not shown when the game
   flips to it, so the screen keeps the last drawn frame.  The game's logic keeps its 60 Hz. */
int port_frameskip, port_skip_draw;
unsigned long long port_frames_skipped;
static struct { int x, y, skipped; } fs_buf[4];
static int fs_n;
/* Remembers whether the drawing of a frame buffer was skipped. */
static void fs_mark(int x, int y, int skipped) {
    for (int i = 0; i < fs_n; i++)
        if (fs_buf[i].x == x && fs_buf[i].y == y) {
            fs_buf[i].skipped = skipped;
            return;
        }
    if (fs_n == 4) {
        memmove(&fs_buf[0], &fs_buf[1], 3 * sizeof fs_buf[0]);
        fs_n = 3;
    }
    fs_buf[fs_n].x = x;
    fs_buf[fs_n].y = y;
    fs_buf[fs_n].skipped = skipped;
    fs_n++;
}
/* Tells whether the frame buffer at a position was skipped. */
static int fs_skipped(int x, int y) {
    for (int i = 0; i < fs_n; i++) if (fs_buf[i].x == x && fs_buf[i].y == y) return fs_buf[i].skipped;
    return 0;
}
void (*port_ot_mark_fn)(u32);       /* set by runtime/ws_topdown.c while --widescreen is on; 0 = no marker test */
void DrawOTag(u32 *ot) {
    {
        extern const char *port_title_bg_path;
        extern int port_title_bg_auto;
        if ((port_title_bg_path || port_title_bg_auto) && port_widescreen) ws_title_bg(ot);
    }
    u32 *p = ot;
    int n = 0,
        sky = port_panel_sky_req ? 1 : 0;
    unsigned h = 2166136261u;
    unsigned long long t0 = port_time_us();
    tex_patch_idle();
    gpu_lists++;
#ifdef __3DS__
    const int skip = port_frameskip && port_skip_draw;
#else   /* (PORT_FORCE_SKIP=N: N tables in every N + 1 skipped, to see on a PC what a 3DS behind its clock does) */
    static int fskip = -1,
               fskip_n;
    if (fskip < 0) fskip = getenv("PORT_FORCE_SKIP") ? atoi(getenv("PORT_FORCE_SKIP")) : 0;
    const int skip = port_frameskip && port_skip_draw;
    /* (the next table's: its PutDrawEnv comes first) */
    if (fskip) {
        port_frameskip = 1;
        port_skip_draw = (++fskip_n % (fskip + 1)) != 0;
    }
#endif
    poly_lean = !hfr_rec && !port_texpack_on && !port_drawdump_path && !port_primlog_on && !port_prompt_icons_on
                && !hfr_test_cut_dx; /* (PORT_PRIMLOG: the objects' polygons too) */
#ifdef __3DS__
    extern int pica_prof_on;
    extern unsigned long long pica_prof[6], port_ticks(void);
    extern unsigned pica_prof_n;
    /* (a drawn table in seven: the skips come in runs of three, a count of all tables only caught the light ones) */
    {
        static unsigned drawn;
        pica_prof_on = !skip && (++drawn % 29) == 0;
    }
    unsigned long long prof_t0 = port_ticks();
#endif
#ifdef __3DS__
    /* the two dry passes over the table's polygons, lines and sprites (shims/gpu_pica.c pica_dry) */
    if (pica_prof_on) {
        extern int pica_dry;
        const GpuState sgs = gs;
        const int stx = tpg.tx,
                  sty = tpg.ty,
                  stp = tpg.tp;
        for (int pass = 1; pass <= 2; pass++) {
            unsigned long long d0 = port_ticks();
            const u32 *q = ot;
            int m = 0;
            pica_dry = pass;
            while (m++ < 200000) {
                u32 tag = *q,
                    next = tag & 0xFFFFFF,
                    len = tag >> 24;
                if (len && (q[1] >> 24) >= 0x20 && (q[1] >> 24) < 0x80) packet(q + 1, len);
                if (next == 0xFFFFFF) break;
                q = (const u32 *)next;
            }
            be->list_end();
            pica_prof[pass] += port_ticks() - d0;
            gs = sgs;
            tpg.tx = stx;
            tpg.ty = sty;
            tpg.tp = stp;
        }
        pica_dry = 0;
        prof_t0 = port_ticks();
    }
#endif
    if (port_frameskip) {
        fs_mark(gs.x1, gs.y1, skip);
        port_frames_skipped += (unsigned)skip;
    }
    /* (the game compacts its ordering tables: the slots' nodes are gone, so a packet's depth is its place in the
       drawing order, far first: its count over the table's count the time before) */
    static int st_init;
    static float st_focus = 0.3f;
    static int st_prev, st_cnt;
    /* (strength, focus, SZ at the screen) */
    if (!st_init) {
        const char *e = getenv("PORT_STEREO_PARAMS");
        st_init = 1;
        if (e) sscanf(e, "%f,%f,%f", &st_s, &st_focus, &st_zf);
    }
    extern int pica_eye_ok;
    static unsigned st_notes_seen;
    const int st_flat = st_notes - st_notes_seen < 64;
    st_notes_seen = st_notes;
    if (!skip) port_stereo_flat = st_flat;
    const int stereo =
        port_stereo_on && pica_eye_ok && port_stereo_k > 0.01f && !skip && !st_flat && be == &port_gpu_pica;
    /* (the right eye's pass starts from here) */
    const GpuState st_gs0 = gs;
    const int st_tx0 = tpg.tx,
              st_ty0 = tpg.ty,
              st_tp0 = tpg.tp;
    st_eye = stereo;
    /* (the backend draws the right eye from the left one's batches) */
    {
        extern int pica_stereo_frame;
        pica_stereo_frame = stereo;
    }
    st_cnt = 0;
    st_dx = 0;
    st_run = 0;
    port_stereo_sh = 0;
    while (n < 200000) {
        u32 tag = *p,
            next = tag & 0xFFFFFF,
            len = tag >> 24;
        n++;
        if (st_eye && len && st_prev > 0 && st_new_depth(p[1] >> 24)) {
            /* 1 farthest .. 0 nearest */
            float d = 1.0f - (float)st_cnt / (float)st_prev;
            if (d < 0) d = 0;
            /* (behind the screen past the focus, up to the widest shift; in front of it before, up to 0.35 of it) */
            const float S = st_s * port_stereo_k;
            float disp = d > st_focus ? S * (d - st_focus) / (1.0f - st_focus) : -0.35f * S * (st_focus - d) / st_focus;
            st_dx = (int)(disp + (disp >= 0 ? 0.5f : -0.5f));
            port_stereo_sh = st_dx;
        }
        if (len) st_cnt++;
        if (sky) {   /* sky = 1 + far packets seen; an ordering table node at slot >= 100 ends the far layer */
            if (p <= ot && p > ot - 808) {
                if (ot - p >= 100) {
                    if (sky > 1) sky_grab();
                    sky = 0;
                }
            } else if (len)
                sky++;
        }
        if (len) {
            /* --widescreen top-down map (runtime/ws_topdown.c): a two-no-op marker packet runs its VRAM uploads here */
            if (len == 2 && port_ot_mark_fn && p[1] == 0x00575354u) port_ot_mark_fn(p[2]);
            if (len == 2 && p[1] == PORT_T3D_MARK && !skip) port_t3d_draw(p[2]);
            if (len == 2 && p[1] == PORT_PIG_MARK && !skip) port_pig_draw(p[2]);
            if (len == 2 && p[1] == PORT_BIRD_MARK && !skip) port_bird_draw(p[2]);
            if (len == 2 && p[1] == PORT_WPN_MARK && !skip) port_weapon_draw(p[2]);
            if (port_dump_packets && port_frame == port_dump_packets) {
                port_printf("PK@%p", (void *)p);
                for (u32 k = 1; k <= len; k++) port_printf(" %08x", p[k]);
                port_printf("\n");
            }
            /* (skipping: still taken are 0x80.. (image moves / loads, the environment) and whatever is drawn with a
               drawing area that is not a screen's: the game fades palettes by drawing over their CLUT rows, and a
               fade-in whose frame was skipped left the ground's textures transparent on an Old 3DS) */
            if (!skip || (p[1] >> 24) >= 0x80 || gs.x2 - gs.x1 < 255 || gs.y2 - gs.y1 < 199) packet(p + 1, len);
            /* the watchdog's "same picture every frame" test */
            for (u32 k = 1; k <= len; k++) h = h * 16777619u ^ p[k];
        }
        if (next == 0xFFFFFF) break;
        p = (u32 *)next;                     /* a native pointer: the whole data image sits below 16 MB */
    }
#ifdef __3DS__
    {   /* every table: its whole time, drawn and skipped apart (pica_ot[0..1] ticks, [2..3] counts) */
        extern unsigned long long pica_ot[4];
        be->list_end();
        unsigned long long dt = port_ticks() - prof_t0;
        pica_ot[skip ? 1 : 0] += dt;
        pica_ot[skip ? 3 : 2]++;
        if (pica_prof_on) {
            pica_prof[0] += dt;
            pica_prof_n++;
            pica_prof_on = 0;
        }
    }
#endif
    st_eye = 0;
    st_dx = 0;
    port_stereo_sh = 0;
    if (st_cnt > 50) st_prev = st_cnt;
    poly_lean = 0;
    gpu_prims += n;
    if (skip) ws_drew = 0;   /* (a table not drawn changed nothing of the wide plane: no copy of it to VRAM) */
    ws_sync_down();
    port_ot_signature = h * 31u + (unsigned)n;
    be->list_end();
#ifdef __3DS__
    if (!skip && be == &port_gpu_pica) {
        extern void pica_submit(void);
        pica_submit();
    }
#endif
    port_prof_draw_us += port_time_us() - t0;
    if (port_verbose > 1) port_printf("[port] DrawOTag %p: %d packets\n", ot, n);
}
/* Psy-Q libgpu: sets the drawing settings and draws a drawing list. */
void DrawOTagEnv(u32 *ot, void *env) {
    PutDrawEnv(env);
    DrawOTag(ot);
}
/* Psy-Q libgpu: draws one primitive. */
void DrawPrim(void *p) {
    u32 *w = p;
    if (w[0] >> 24) {
        packet(w + 1, w[0] >> 24);
        be->list_end();
    }
}

/* libgpu helpers that are not in LIB_KEEP (their Psy-Q C ports clash with the shared headers) */
u32 get_mode(int dfe, int dtd, u16 tpage) {
    return 0xE1000000u | (dtd ? 0x200 : 0) | (dfe ? 0x400 : 0) | (tpage & 0x9FF);
}
/* GPU command for the top left corner of the drawing area. */
u32 get_cs(s16 x, s16 y) {
    x = x < 0 ? 0 : x > 1023 ? 1023 : x;
    y = y < 0 ? 0 : y > 1023 ? 1023 : y;
    return 0xE3000000u | ((y & 0x3FF) << 10) | (x & 0x3FF);
}
/* GPU command for the bottom right corner of the drawing area. */
u32 get_ce(s16 x, s16 y) {
    x = x < 0 ? 0 : x > 1023 ? 1023 : x;
    y = y < 0 ? 0 : y > 1023 ? 1023 : y;
    return 0xE4000000u | ((y & 0x3FF) << 10) | (x & 0x3FF);
}
/* GPU command for the drawing offset. */
u32 get_ofs(s16 x, s16 y) { return 0xE5000000u | ((y & 0x7FF) << 11) | (x & 0x7FF); }
/* GPU command for the texture window. */
u32 get_tw(RECT *r) {
    if (!r) return 0;
    u32 a = (-r->w & 0xFF) >> 3,
        b = (-r->h & 0xFF) >> 3,
        c = (r->x >> 3) & 0x1F,
        d = (r->y >> 3) & 0x1F;
    return 0xE2000000u | (d << 15) | (c << 10) | (b << 5) | a;
}
typedef struct { u32 tag; u32 code[2]; } DR_MODE;
/* Psy-Q libgpu: makes a primitive that changes the drawing mode. */
void SetDrawMode(DR_MODE *p, int dfe, int dtd, int tpage, RECT *tw) {
    p->tag = (p->tag & 0xFFFFFF) | (2u << 24);
    p->code[0] = get_mode(dfe, dtd, tpage);
    p->code[1] = get_tw(tw);
}
typedef struct { u32 tag; u32 code[1]; } DR_AREA;
/* Psy-Q libgpu: makes a primitive that changes the drawing area. */
void SetDrawArea(DR_AREA *p, RECT *r) {
    p->tag = (p->tag & 0xFFFFFF) | (2u << 24);
    p->code[0] = get_cs(r->x, r->y);
}
/* Psy-Q libgpu: makes a primitive that changes the drawing offset. */
void SetDrawOffset(DR_AREA *p, u16 *ofs) {
    p->tag = (p->tag & 0xFFFFFF) | (1u << 24);
    p->code[0] = get_ofs(ofs[0], ofs[1]);
}
/* Psy-Q libgpu: makes a primitive that changes the texture window. */
void SetTexWindow(DR_AREA *p, RECT *tw) {
    p->tag = (p->tag & 0xFFFFFF) | (1u << 24);
    p->code[0] = get_tw(tw);
}

/* ------------------------------------------------------------------ display + PNG frame dumps */
const char *port_dump_dir;
const char *port_dump_window_dir;
/* --shader PRESET.glslp, --shader-param NAME=VALUE (gpu_gl_shader.inc; docs/PORT.md "RetroArch shaders") */
const char *port_shader_path;
char port_shader_params[32][96];
int port_n_shader_params;
const char *port_shader_preview;   /* --shader-preview SRC.png:OUT.png[:WxH] */     /* --dump-window DIR (OpenGL: shims/gpu_gl.c overlay_swap) */
int port_dump_every = 10;
int port_dump_from;                     /* --dump-from N: no frame dumps before vblank N */
int port_dump_vram;

static u32 crc_tab[256];
/* Check sum used by the PNG files. */
static u32 crc32(u32 c, const u8 *p, int n) {
    if (!crc_tab[1])
        for (u32 i = 0; i < 256; i++) {
            u32 k = i;
            for (int j = 0; j < 8; j++) k = k & 1 ? 0xEDB88320u ^ (k >> 1) : k >> 1;
            crc_tab[i] = k;
        }
    c = ~c;
    while (n--) c = crc_tab[(c ^ *p++) & 255] ^ (c >> 8);
    return ~c;
}
/* Writes a 32-bit number, high byte first. */
static void be32(u8 *p, u32 v) {
    p[0] = v >> 24;
    p[1] = v >> 16;
    p[2] = v >> 8;
    p[3] = v;
}
/* Writes one chunk of a PNG file. */
static void chunk(FILE *fd, const char *type, const u8 *data, u32 n) {
    u8 h[8];
    be32(h, n);
    memcpy(h + 4, type, 4);
    fwrite(h, 1, 8, fd);
    u32 c = crc32(0, h + 4, 4);
    if (n) {
        fwrite(data, 1, n, fd);
        c = crc32(c, data, n);
    }
    be32(h, c);
    fwrite(h, 1, 4, fd);
}
/* RGB8 PNG with stored (uncompressed) deflate blocks: no zlib needed */
/* grown for the --internal-res frames */
static u8 *png_buf, *raw_rows;
static size_t png_cap;
/* Writes an RGB image as a PNG file. */
static int write_png(const char *path, const u8 *rgb, int w, int h) {
    size_t need = (size_t)(w * 3 + 1) * h;
    if (need > png_cap) {
        free(png_buf);
        free(raw_rows);
        png_buf = (u8 *)malloc(need + need / 65535 * 5 + 65536);
        raw_rows = (u8 *)malloc(need);
        png_cap = png_buf && raw_rows ? need : 0;
        if (!png_cap) return -1;
    }
    FILE *fd = fopen(path, "wb");
    if (!fd) return -1;
    static const u8 sig[8] = { 137, 'P', 'N', 'G', 13, 10, 26, 10 };
    fwrite(sig, 1, 8, fd);
    u8 ihdr[13];
    be32(ihdr, w);
    be32(ihdr + 4, h);
    ihdr[8] = 8;
    ihdr[9] = 2;
    ihdr[10] = ihdr[11] = ihdr[12] = 0;
    chunk(fd, "IHDR", ihdr, 13);
    int stride = w * 3 + 1,
        total = stride * h;
    for (int y = 0; y < h; y++) {
        raw_rows[y * stride] = 0;
        memcpy(raw_rows + y * stride + 1, rgb + y * w * 3, w * 3);
    }
    u8 *o = png_buf;
    *o++ = 0x78;
    *o++ = 0x01;
    u32 a = 1,
        b = 0;
    for (int i = 0; i < total; i++) {
        a = (a + raw_rows[i]) % 65521;
        b = (b + a) % 65521;
    }
    for (int off = 0; off < total || off == 0;) {
        int n = total - off > 65535 ? 65535 : total - off;
        *o++ = off + n >= total;
        *o++ = n & 255;
        *o++ = n >> 8;
        *o++ = ~n & 255;
        *o++ = (~n >> 8) & 255;
        memcpy(o, raw_rows + off, n);
        o += n;
        off += n;
        if (!n) break;
    }
    be32(o, (b << 16) | a);
    o += 4;
    chunk(fd, "IDAT", png_buf, (u32)(o - png_buf));
    chunk(fd, "IEND", 0, 0);
    fclose(fd);
    return 0;
}
/* the displayed frame as RGB (window presents of the software path, frame dumps): allocated the first time it is used,
   so it is not in the program image of a build that never uses it (the 3DS draws with the pica backend) */
static u8 *frame_rgb_buf;
/* Returns the buffer for the 24-bit picture, reserving it the first time. */
static u8 *frame_rgb_get(void)
{
    if (!frame_rgb_buf && !(frame_rgb_buf = malloc((size_t)1024 * 512 * 3))) {
        port_printf("[gpu] no memory for the frame buffer\n");
        exit(1);
    }
    return frame_rgb_buf;
}
#define frame_rgb (frame_rgb_get())
/* the displayed area has a wide copy (--widescreen) */
static int ws_frame(const RECT *d, int W, int rgb24) {
    if (!port_widescreen || W != 320 || rgb24) return 0;
    for (int k = 0; k < ws_nareas; k++)
        if (ws_areas[k].x == (d->x & 1023) && ws_areas[k].y <= (d->y & 511)
            && (d->y & 511) < ws_areas[k].y + ws_areas[k].h)
            return 1;
    return 0;
}
/* the displayed area (DISPENV.disp) and its colour depth (1: 24-bit), for runtime/movie_subs.c's end credits card */
void port_gpu_disp(int *x, int *y, int *w, int *h, int *rgb24) {
    RECT *d = (RECT *)cur_dispenv;
    *x = d->x & 1023;
    *y = d->y & 511;
    *w = d->w > 0 ? d->w : 320;
    *h = d->h > 0 ? d->h : 240;
    *rgb24 = cur_dispenv[0x11];
}
/* converts the displayed area (DISPENV.disp, 15-bit or 24-bit mode) to RGB8; returns its size */
int port_gpu_frame(u8 *rgb, int *w, int *h) {
    RECT *d = (RECT *)cur_dispenv;
    int rgb24 = cur_dispenv[0x11];
    int W = d->w > 0 ? d->w : 320,
        H = d->h > 0 ? d->h : 240;
    if (W > 1024) W = 1024;
    if (H > 512) H = 512;
    if (ws_frame(d, W, rgb24)) {
        int bx = ws_base(d->x & 1023),
            WW = 320 + 2 * port_widescreen,
            Y0 = ((d->y & 511) - WSS - port_zoom_top) & 511;
        H += WSZ;
        if (be->ws_read && disp_mask) be->ws_read(bx, Y0, WW, H, &wvram[Y0][bx], WS_STRIDE);
        for (int y = 0; y < H; y++) for (int x = 0; x < WW; x++) {
            u8 *o = rgb + (y * WW + x) * 3;
            u16 c = disp_mask ? wvram[(Y0 + y) & 511][bx + x] : 0;
            o[0] = (c & 31) << 3 | (c & 31) >> 2;
            o[1] = ((c >> 5) & 31) << 3 | ((c >> 5) & 31) >> 2;
            o[2] = ((c >> 10) & 31) << 3 | ((c >> 10) & 31) >> 2;
        }
        *w = WW;
        *h = H;
        return 0;
    }
    if (disp_mask) be->vram_read(d->x & 1023, d->y & 511, rgb24 ? W * 3 / 2 : W, H);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        u8 *o = rgb + (y * W + x) * 3;
        if (!disp_mask) {
            o[0] = o[1] = o[2] = 0;
            continue;
        }
        if (rgb24) {
            const u8 *row = (const u8 *)&vram[(d->y + y) & 511][0];
            int bx = (d->x * 2 + x * 3) & 2047;
            o[0] = row[bx];
            o[1] = row[(bx + 1) & 2047];
            o[2] = row[(bx + 2) & 2047];
        } else {
            u16 c = vram[(d->y + y) & 511][(d->x + x) & 1023];
            o[0] = (c & 31) << 3 | (c & 31) >> 2;
            o[1] = ((c >> 5) & 31) << 3 | ((c >> 5) & 31) >> 2;
            o[2] = ((c >> 10) & 31) << 3 | ((c >> 10) & 31) >> 2;
        }
    }
    *w = W;
    *h = H;
    return 0;
}
/* --debug-menu overlay (runtime/debugmenu.c): a GP0-02-style fill at (x, y) of the displayed frame (the wide plane
   when the frame is a --widescreen one, x relative to its 4:3 part); returns 0 when the display is not 15-bit */
int port_gpu_overlay_fill(int x, int y, int w, int h, u16 c) {
    RECT *d = (RECT *)cur_dispenv;
    int W = d->w > 0 ? d->w : 320;
    if (cur_dispenv[0x11] || !disp_mask) return 0;
    if (w <= 0 || h <= 0) return 1;
    if (ws_frame(d, W > 1024 ? 1024 : W, 0)) {
        int bx = ws_base(d->x & 1023) + port_widescreen + x,
            by = (d->y + y - WSS - port_zoom_top) & 511;   /* (--zoom-out: y from the taller frame's top) */
        if (be->ws_fill) be->ws_fill(bx, by, w, h, c);
        else for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) wvram[(by + j) & 511][bx + i] = c;
    } else
        be->fill((d->x + x) & 1023, (d->y + y) & 511, w, h, c);
    return 1;
}
/* Ends the drawing of an overlay. */
void port_gpu_overlay_end(void) {
    if (be->list_end) be->list_end();
}
/* the displayed picture's height: 240 NTSC, 256 PAL */
int port_gpu_display_h(void) {
    RECT *d = (RECT *)cur_dispenv;
    int h = d->h > 0 ? d->h : 240;
    return h > 512 ? 512 : h;
}
/* the rows an overlay fill can use (runtime/colview.c clips to them): the displayed picture's height, 240 NTSC, 256 PAL,
   and with --zoom-out the rows above and below it; *top: the row of the game's own y 0 */
int port_gpu_overlay_rows(int *top) {
    RECT *d = (RECT *)cur_dispenv;
    int W = d->w > 0 ? d->w : 320,
        h = d->h > 0 ? d->h : 240,
        wide = ws_frame(d, W > 1024 ? 1024 : W, 0);
    *top = wide ? port_zoom_top : 0;
    if (wide) h += WSZ;
    return h > 512 ? 512 : h;
}
/* Builds the file name of a dump for the current frame. */
static void path_for(char *buf, const char *kind) {
    snprintf(buf, 512, "%s/%s%06d.png", port_dump_dir, kind, port_frame);
}
/* the window present of the displayed frame (port_gpu_vblank; --fps: every present, interpolated or not) */
static void present_window(void) {
    {
        RECT *d = (RECT *)cur_dispenv;
        int w = d->w > 0 ? d->w : 320,
            h = d->h > 0 ? d->h : 240;
        if (w > 1024) w = 1024;
        if (h > 512) h = 512;
        if (port_frameskip && fs_skipped(d->x & 1023, d->y & 511)) {   /* (a buffer whose frame was not drawn) */
#ifdef __3DS__
            if (be == &port_gpu_pica) {
                extern void port_n3ds_present_pending(void);
                port_n3ds_present_pending();
            }
#endif
            return;
        }
        /* the GL backend blits the display area itself; the software one goes through RGB24 and an SDL_Renderer;
           the 24-bit mode (MDEC movies) is read out as RGB24 on both and shown by the backend's present_rgb when it
           has one (GL: its own texture; an SDL_Renderer on the GL window would be a second device on it) */
        /* --lrg-videos: Limited Run's HD picture of the movie in place of the disc's (runtime/lrg_video.c; the disc's
           frame, read out, fills the hole of the lines it draws again) */
        extern int port_lrgv_active(void);
        extern const unsigned char *port_lrgv_present(const unsigned char *, int, int, int *, int *);
        if (port_lrgv_active()) {
            int hw, hh;
            port_gpu_frame(frame_rgb, &w, &h);
            const unsigned char *hd = port_lrgv_present(frame_rgb, w, h, &hw, &hh);
            if (hd) {
                if (!be->present_rgb || !be->present_rgb(hd, hw, hh)) port_window_frame(hd, hw, hh);
                return;
            }
            w = d->w > 0 ? d->w : 320;
            h = d->h > 0 ? d->h : 240;
            if (w > 1024) w = 1024;
            if (h > 512) h = 512;
        }
        if (cur_dispenv[0x11]) {
            port_gpu_frame(frame_rgb, &w, &h);
            if (!be->present_rgb || !be->present_rgb(frame_rgb, w, h)) port_window_frame(frame_rgb, w, h);
        } else if (be->ws_present && disp_mask && ws_frame(d, w, 0)
                   && be->ws_present(ws_base(d->x & 1023), ((d->y & 511) - WSS - port_zoom_top) & 511,
                                     320 + 2 * port_widescreen, h + WSZ)) {
        } else if (!be->present(d->x & 1023, d->y & 511, w, h, !disp_mask)) {
            port_gpu_frame(frame_rgb, &w, &h);
            port_window_frame(frame_rgb, w, h);
        }
    }
}

/* runtime/panel.c (--second-screen / --dump-panel): its PNG dumps */
int port_gpu_write_png(const char *path, const u8 *rgb, int w, int h) { return write_png(path, rgb, w, h); }
/* Makes a folder. */
void port_mkdir(const char *dir) {
#ifdef _WIN32
    _mkdir(dir);
#else
    mkdir(dir, 0777);
#endif
}

/* --show-collision (runtime/colview.c) and --debug-menu (runtime/debugmenu.c), filled into the displayed frame: at the
   vblank, or with --fps in every present (hfr.inc: the game flips right after the vblank, so what the vblank drew into
   was never presented).  back: how far an interpolated picture is behind the displayed frame, 0..1 */
extern int port_show_collision, port_debug_menu;
/* Tells whether a debug overlay is shown. */
static int overlays_on(void) { return port_show_collision || port_debug_menu; }
/* Draws the collision view and the debug menu over the picture. */
static void draw_overlays(float back) {
    extern void port_colview_draw(float back);
    extern void port_debug_draw(void);
    if (port_show_collision) port_colview_draw(back);
    if (port_debug_menu) port_debug_draw();
}

extern int port_hz;
#include "hfr.inc"

/* --zoom-out: the rooms where the rows above show nothing of the room (checked at the debug select's start point of
   every room, 2026-12-16): the pre-rendered picture rooms (the game letterboxes their 224-line pictures) and the Trick
   Room's wall (the top-down maps zoom out since 2026-12-17: runtime/ws_topdown.c draws their rows).  There the frame keeps its width and loses the rows (the window shows bars above and
   below, the picture at the same scale as in the other rooms).  area << 8 | section */
static const unsigned short zoom_flat[] = {
    0x0201, 0x040D,
    0x1003, 0x1006, 0x1102,
    0x1301, 0x0C0D };
int port_zoom_base_pad;   /* --zoom-out: the --widescreen pad of the screen without the zoom (main.c) */
static int zoom_cfg_top;  /* --zoom-out's rows (0: off) */
int port_zoom_user_off;   /* the zoom action (shims/pad.c) or --zoom-start off: no zoom out until it is pressed */
/* --zoom-out: the rows shown over a picture room's frame (the option's, plus the 16 of the letterbox it uncovers; those
   16 alone with --widescreen or port_ws_fill43: the Small Strange Room, its only user, shows them), 0 when off.  For the actors the game parks over the frame (runtime/ws_entrance.c) */
int port_zoom_rows_over(void) { return port_zoom_on && zoom_cfg_top > 0 ? zoom_cfg_top + 16 : port_widescreen > 0 || port_ws_fill43 ? 16 : 0; }
/* zoom_drop_flat: the purified Forest of 100 Flowers' right entrance.  Its model has seven flat grey quads over the trees,
   above the 4:3 frame, that the rows above showed; gp0 does not draw them with the zoom on */
static void zoom_room(void) {
    static int top = -1, bot, pad;
    int menu = 0;
    const u8 *g = (const u8 *)port_ram_ptr(PORT_A_GAME);
    unsigned k;
    int flat = 0, play_off = 0;
    if (!port_zoom_on || !g) return;
    if (top < 0) {
        top = zoom_cfg_top = port_zoom_top;
        bot = port_zoom_bot;
        pad = port_widescreen;
    }
    k = (unsigned)(*(const u16 *)g & 0xFF) << 8 | (*(const u16 *)(g + 2) & 0xFF);
    for (unsigned i = 0; i < sizeof zoom_flat / sizeof zoom_flat[0]; i++)
        if (zoom_flat[i] == k) flat = 1;
    {   /* only in play: the main task (task 0, port_hiram) in the game (+0x48 = 1, 1) and in an area mode
           (gameplayStateDispatcher, +0x4C: 1 the normal one, 2 / 4 / 5 / 6 the special rooms'); not 0 (loading), 3
           (the menu screens: inventory, save, load, map ...), 7 / 8 (the area transition, game over), nor the title,
           the movies (port_movie_streaming: also the ones played in an area) and the menus before the game.  Those
           draw for 4:3 / 16:9 and showed the rows above as a flat band (the user, 2026-12-16) */
        const u16 *w = (const u16 *)((const u8 *)port_hiram + 0x48);
        int m = w[2];
        static int was = -1;
        extern int port_movie_streaming(void);
        if (!(w[0] == 1 && w[1] == 1 && (m == 1 || m == 2 || (m >= 4 && m <= 6))) || port_movie_streaming()) flat = menu = 1;
        /* the zoom action turned it off (shims/pad.c, L2 by default): the frame of the screen without the zoom, as in
           the menus, but in play the culls keep the zoom's width (below) */
        if (port_zoom_user_off && !menu) flat = menu = play_off = 1;
        if (flat != was && port_verbose) port_printf("[gpu] frame %d: zoom out %s (task %u %u %u, room %04x)\n", port_frame, flat ? "off" : "on", w[0], w[1], m, k);
        was = flat;
    }
    port_zoom_top = flat ? 0 : top;
    port_zoom_bot = flat ? 0 : bot;
    zoom_drop_flat = !flat && top > 0 && k == 0x0101;
    /* the menus and movies: the frame of the screen without the zoom (the pad of the same screen shape for 256 / 224
       rows), so they fill the window as they do without --zoom-out (the user, 2026-12-16: no bars over the menus) */
    port_widescreen = menu ? port_zoom_base_pad : pad;
    /* the zoom action off in play: the culls (and the widescreen modules' side pieces) keep the zoom's width, out of
       sight, so what the game and those modules set up for the sides is there when it is turned on (with the
       screen's width the sides stayed empty until the next room: the Village's hill, the Lake's cliff).  The layouts
       (HUD, titles) take port_widescreen then: port_prelude.h PORT_WS_HUD */
    port_ws_cull = play_off ? pad : port_widescreen;
}
/* Updates the camera zoom for the current room. */
void port_zoom_update(void) { zoom_room(); }
/* Once per frame: updates the zoom, shows the picture and writes the dumps that were asked for. */
void port_gpu_vblank(void) {
    zoom_room();
    {
        const u16 *g = (const u16 *)port_ram_ptr(PORT_A_GAME);
        inlet_on = g && port_ws_cull > 0 && (g[0] == 4 || g[0] == 12) && g[1] == 1;
        if (!inlet_on) inlet_clut = 0;
        canopy_quad_on = g && port_ws_cull > 0 && g[0] == 1 && g[1] == 0;
        evil5_wall_on = g && port_ws_cull > 0 && g[0] == 14 && g[1] == 4;
    }
    extern int port_turbo;
    if (port_turbo) hfr_pause();
    /* (--fps: the presents draw them; here only for --dump-frames, which reads the frame below) */
    if (!(port_hfr_fps && h_init && !port_turbo) || port_dump_dir) draw_overlays(0);
    {
        extern void port_ach_vblank(void);   /* runtime/achievements.c */
        port_ach_vblank();
        extern void port_am_vblank(void);   /* runtime/ach_menu.c: the achievements screen's canvas, while open */
        port_am_vblank();
    }
    {
        extern int port_panel_on;
        extern void port_panel_vblank(void);
        extern unsigned long long port_prof_panel_us;
        if (port_panel_on) {
            unsigned long long t0 = port_time_us();
            port_panel_vblank();
            port_prof_panel_us += port_time_us() - t0;
        }
    }
    if (port_hfr_fps && !h_init && port_window && port_hfr_fps != -2 && hfr_rate() <= port_hz + 2) {
        /* --fps N / auto at or below the logic rate (a 60 Hz display at --hz 60): no time between two vblanks to fill.
           Interpolating there showed replayed / blended frames in place of real ones (movies flickered on an AYN
           Thor) */
        port_printf(
            "[gpu] --fps: the display runs at %d Hz, not above the game's %d Hz: "
            "one present per vblank (no interpolation)\n",
            hfr_rate(), port_hz);
        port_hfr_fps = 0;
    }
    /* (the turbo action, shims/pad.c: plain presents, no interpolation) */
    if (port_hfr_fps && !port_turbo) hfr_vblank();   /* --fps: the presents happen in port_hfr_wait */
    else if (port_window) present_window();
    if (!port_dump_dir || port_dump_every <= 0 || port_frame % port_dump_every || port_frame < port_dump_from) return;
#ifdef _WIN32
    _mkdir(port_dump_dir);
#else
    mkdir(port_dump_dir, 0777);
#endif
    char path[512];
    int w, h;
    port_gpu_frame(frame_rgb, &w, &h);
    path_for(path, "frame_");
    if (write_png(path, frame_rgb, w, h)) port_printf("[gpu] cannot write %s\n", path);
#ifndef __3DS__
    /* --stereo on a PC: the right eye's picture beside it (right_*.png) */
    if (port_stereo_on && be == &port_gpu_pica) {
        extern int pica_eye_frame(u8 *rgb, int x, int y, int w, int h);
        RECT *d = (RECT *)cur_dispenv;
        if (!cur_dispenv[0x11] && pica_eye_frame(frame_rgb, d->x & 1023, d->y & 511, w, h)) {
            path_for(path, "right_");
            if (write_png(path, frame_rgb, w, h)) port_printf("[gpu] cannot write %s\n", path);
        }
    }
#endif
    {   /* --internal-res N > 1 on OpenGL: the display area at N x as well (hd_*.png) */
        extern int port_internal_res;
        extern int port_gl_frame_hd(u8 *rgb, int x, int y, int w, int h, int wide, int *ow, int *oh);
        RECT *d = (RECT *)cur_dispenv;
        int W = d->w > 0 ? d->w : 320,
            H = d->h > 0 ? d->h : 240,
            ow, oh, wide;
        if (W > 1024) W = 1024;
        if (H > 512) H = 512;
        wide = ws_frame(d, W, cur_dispenv[0x11]);
        if (port_internal_res > 1 && be == &port_gpu_gl && disp_mask && !cur_dispenv[0x11]) {
            static u8 *hd;
            if (!hd) hd = (u8 *)malloc((size_t)2048 * 512 * 3 * port_internal_res * port_internal_res);
            if (hd
                && !port_gl_frame_hd(hd, wide ? ws_base(d->x & 1023) : d->x & 1023,
                                     wide ? ((d->y & 511) - WSS - port_zoom_top) & 511 : d->y & 511,
                                     wide ? 320 + 2 * port_widescreen : W, wide ? H + WSZ : H, wide, &ow, &oh)) {
                /* GL rows are bottom-up in memory order = VRAM top-down: already in PNG order */
                path_for(path, "hd_");
                write_png(path, hd, ow, oh);
            }
        }
    }
    if (port_dump_vram) {
        be->vram_read(0, 0, 1024, 512);
        for (int y = 0; y < 512; y++) for (int x = 0; x < 1024; x++) {
                u16 c = vram[y][x];
                u8 *o = frame_rgb + (y * 1024 + x) * 3;
                o[0] = (c & 31) << 3;
                o[1] = ((c >> 5) & 31) << 3;
                o[2] = ((c >> 10) & 31) << 3;
        }
        path_for(path, "vram_");
        write_png(path, frame_rgb, 1024, 512);
        /* research: the words as they are (the PNG drops bit 15) */
        {
            const char *e = getenv("PORT_VRAM_RAW");
            FILE *f = e ? fopen(e, "wb") : 0;
            if (f) {
                fwrite(vram, 2, 1024 * 512, f);
                fclose(f);
            }
        }
    }
}
/* runtime/panel_side.c (second screen, opt-in): the VRAM as the game left it, rect (x, y, w, h) brought up to date
   first */
const unsigned short *port_gpu_vram(int x, int y, int w, int h) {
    be->vram_read(x, y, w, h);
    return &vram[0][0];
}

/* the rewind action (runtime/rewind.c): VRAM (the software renderer's picture, the OpenGL renderer's CPU mirror of
   what the host wrote), the drawing / display environments and the texture page state.  The wide plane is not: it
   holds the wide frames, drawn again every frame. */
void port_gpu_rw(void) {
    port_rw_add(vram_store, sizeof vram_store, PORT_RW_VRAM, "VRAM");
    port_rw_add(&port_gs, sizeof port_gs, PORT_RW_PLAIN, "GP0 state");
    port_rw_add(&tpg, sizeof tpg, PORT_RW_PLAIN, "texture page");
    port_rw_add(&tp_x, sizeof tp_x, PORT_RW_PLAIN, "tp_x");
    port_rw_add(&tp_y, sizeof tp_y, PORT_RW_PLAIN, "tp_y");
    port_rw_add(&tp_depth, sizeof tp_depth, PORT_RW_PLAIN, "tp_depth");
    port_rw_add(&clut_x, sizeof clut_x, PORT_RW_PLAIN, "clut_x");
    port_rw_add(&clut_y, sizeof clut_y, PORT_RW_PLAIN, "clut_y");
    port_rw_add(cur_drawenv, sizeof cur_drawenv, PORT_RW_PLAIN, "DRAWENV");
    port_rw_add(cur_dispenv, sizeof cur_dispenv, PORT_RW_PLAIN, "DISPENV");
    port_rw_add(&disp_mask, sizeof disp_mask, PORT_RW_PLAIN, "display mask");
}
/* a rectangle of vram_store was put back: the backend's copy follows (OpenGL: uploaded) */
void port_gpu_vram_restored(int x, int y, int w, int h) {
    if (be->vram_written) be->vram_written(x, y, w, h);
}
