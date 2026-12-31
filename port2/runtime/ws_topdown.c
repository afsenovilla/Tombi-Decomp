/* --widescreen in the top-down areas (I0NFO Dwarf Village, I0NFO2 Baccus Village / Baccus Lake and the other
 * overhead rooms; docs/PORT.md "Widescreen", "Top-down map").
 *
 * The overhead background is not a model: it is the room's whole map picture (an 8 bpp TIM kept in RAM, scratch
 * 0x1F800394) of which the game uploads, every frame, a 384 x 288 window (12 x 9 tiles of 32 px around the camera;
 * USA / JP: 384 x 256) into fixed VRAM (tpages 0x300 / 0x380 and a strip page), and draws it as five SPRTs
 * (`topdownDrawMapLayers` / `overheadDrawMapLayers`, two in the USA / JP builds).  The window is 32 px wider than the
 * 4:3 screen on each side at most, so on a wide frame the columns past it stayed black, and as the camera moved the
 * map, and the objects standing on it, appeared in 32-px pieces.
 *
 * The VRAM has no room for a wider window, so the same VRAM is used again in the same frame: the hook at the end of
 * the draw function (port/fixes.txt -> port_ws_overhead_map) links, ahead of the game's map packets in its ordering
 * table bucket, for the window one width to the left and one to the right (as far as each shows on the wide frame):
 * a marker packet (two GP0 no-ops), then a copy of the game's DR_MODE + SPRT pairs moved by the window width and
 * clipped to the wide frame and the picture.  When the GPU shim reaches a marker (shims/gpu.c DrawOTag ->
 * port_ws_overhead_mark) the picture pixels of that window are uploaded into the game's VRAM rects (LoadImage, so
 * both renderers, --fps replay and the texture tools see an ordinary upload); a last marker puts back what the game
 * uploaded before its own map packets run.  So the game's picture, tiles and palette, nothing else.
 *
 * On OpenGL no strip goes through VRAM: every upload in the middle of the list is internal resolution squared times its
 * size, into the texture being drawn to, which a phone's tiled GPU answers by storing and reloading the whole of it
 * (with --zoom-out up to 25 windows a frame: Baccus Lake crawled on a handheld, 2026-12-24).  There the picture is a
 * texture of its own, sent once per room (gpu_gl.c port_gl_map_texture), and a marker only says where in it the strips
 * after it read (PortTexRep.idx); the palette is still the CLUT in VRAM.
 *
 * Identity when off: nothing is linked and no marker exists without --widescreen; the gpu.c test is one compare.
 *
 * A picture that does not reach the wide frame's edge (Hidden Village: narrower than the frame; Dwarf Village: black
 * padding columns) is dealt with in ws_topdown_gen.inc (previews, off by default: --ws-topdown-gen on). */
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "port_runtime.h"
#include "../shims/gpu_pica.h"
#include "../shims/gpu_backend.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef short s16;
typedef struct { s16 x, y, w, h; } RECT;

extern int port_widescreen, port_ws_cull;
extern int port_texpack_on;               /* shims/texpack.c */
extern int LoadImage(RECT *, u32 *);
extern u16 *port_vram(void);
extern char *NEXT_PRIM;
extern char *CURRENT_OT;
extern void (*port_ot_mark_fn)(u32);

#define OT_MARK 0x00575354u               /* GP0 0x00 (no-op) with "WST" in its parameter bits: shims/gpu.c */
#define MAXR 5                            /* map SPRTs: 5 (PAL), 2 (USA / JP) */
#define SLOTS 4                           /* parameter sets in flight (one per ordering table, double-buffered) */

typedef struct {
    int x, y, w, h;                       /* VRAM rect of the game's SPRT (halfwords) */
    int ex, ey;                           /* its place in the map window (px) */
} Rect;
typedef struct {
    int used;
    const u8 *pic;                        /* picture pixels, bytes per row, size (px) */
    int stride, pw, ph;
    int px0, py0;                         /* picture px at the window's top left */
    int ww;                               /* window width (px) */
    int n;
    Rect r[MAXR];
    int wh;                               /* window height (px) */
    /* uploads per batch (k = -2..2 sideways, kv = -2..2 up / down); tx..cy: the strip SPRT's texels (the pica
       path) */
    struct { int k, kv, ri, du, dw, j0, j1, tx, ty, u, v, cx, cy; } up[25 * MAXR];
    int nup;
    int gl;                               /* the strips read the picture's own texture (OpenGL): no upload */
    unsigned gltex;                       /* that texture, once the slot's first marker has asked for it */
    int pica;                             /* the strips go to the pica backend's own slots, not into VRAM (below) */
    /* save: MAXR rows, allocated the first time the VRAM path needs them (the pica path of the 3DS never does: not
       in its program image) */
    u16 (*save)[256 * 256 / 2 + 8 * 128];
    int saved[MAXR];
} Slot;
static Slot slots[SLOTS];
static int slot_next;

/* Reads a little-endian 32-bit number. */
static u32 rd32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }
/* Reads a little-endian 16-bit number. */
static u16 rd16(const u8 *p) { return (u16)(p[0] | p[1] << 8); }

/* uploads batch k's pieces of the picture into the game's VRAM rects (first saving what the game put there) */
static void upload(Slot *s, int k, int kv)
{
    static u16 buf[256 * 288];
    for (int i = 0; i < s->nup; i++) {
        if (s->up[i].k != k || s->up[i].kv != kv) continue;
        Rect *r = &s->r[s->up[i].ri];
        int du = s->up[i].du, dw = s->up[i].dw, j0 = s->up[i].j0, j1 = s->up[i].j1;
        if (!s->saved[s->up[i].ri]) {     /* what the game uploaded there, put back by the last marker */
            const u16 *vram = port_vram();
            if (!s->save && !(s->save = calloc(MAXR, sizeof s->save[0]))) continue;
            for (int j = 0; j < r->h; j++)
                memcpy(&s->save[s->up[i].ri][j * r->w], vram + (r->y + j) * 1024 + r->x, (size_t)r->w * 2);
            s->saved[s->up[i].ri] = 1;
        }
        int pcol = s->px0 + r->ex + k * s->ww + du;
        for (int j = j0; j < j1; j++)
            memcpy((u8 *)buf + (size_t)(j - j0) * dw,
                   s->pic + (size_t)(s->py0 + r->ey + kv * s->wh + j) * s->stride + pcol,
                   (size_t)dw);
        RECT rc = { (s16)(r->x + du / 2), (s16)(r->y + j0), (s16)(dw / 2), (s16)(j1 - j0) };
        LoadImage(&rc, (u32 *)buf);
    }
}

/* OpenGL: batch k's sprites, in the order they are linked, read the picture's own texture.  The --fps records keep
   pointers to these: the ring outlives the four of them (at most 25 * MAXR a list) */
static void strips(Slot *s, int k, int kv)
{
    static PortTexRep ring[2048];
    static int at;
    for (int i = 0; i < s->nup && port_strip_n < PORT_STRIPS; i++) {
        if (s->up[i].k != k || s->up[i].kv != kv) continue;
        const Rect *r = &s->r[s->up[i].ri];
        PortTexRep *t = &ring[at++ % 2048];
        t->gltex = s->gltex;
        t->ou = s->up[i].u - (s->px0 + r->ex + k * s->ww + s->up[i].du);
        t->ov = s->up[i].v - (s->py0 + r->ey + kv * s->wh + s->up[i].j0);
        t->w = s->pw;
        t->h = s->ph;
        t->idx = 1;
        port_strip_rep[port_strip_n++] = t;
    }
}

/* shims/gpu.c, at a marker packet in DrawOTag: id = slot * 32 + batch, batch = (kv + 2) * 5 + k + 2 (the pica path:
   kv = 0, so batch 10 + k + 2), batch 31 = put the game's VRAM back */
#define BATCH_END 31
/* Marks a cached map tile as used in this frame. */
static void mark(u32 id)
{
    Slot *s = &slots[(id >> 5) % SLOTS];
    int batch = id & 31;
    if (!s->used) return;
    /* the pica backend (the 3DS): the strips' pieces go to slots of its own, the game's VRAM is left alone */
    if (s->pica) {
        if (batch != BATCH_END) {
            batch -= 10;
            PicaStrip pieces[2 * MAXR];
            int n = 0;
            for (int i = 0; i < s->nup && n < 2 * MAXR; i++) {
                if (s->up[i].k != batch - 2) continue;
                Rect *r = &s->r[s->up[i].ri];
                pieces[n].pic = s->pic;
                pieces[n].stride = s->stride;
                pieces[n].col = s->px0 + r->ex + s->up[i].k * s->ww + s->up[i].du;
                pieces[n].row = s->py0 + r->ey + s->up[i].j0;
                pieces[n].w = s->up[i].dw;
                pieces[n].h = s->up[i].j1 - s->up[i].j0;
                pieces[n].tx = s->up[i].tx;
                pieces[n].ty = s->up[i].ty;
                pieces[n].u = s->up[i].u;
                pieces[n].v = s->up[i].v;
                pieces[n].cx = s->up[i].cx;
                pieces[n].cy = s->up[i].cy;
                n++;
            }
            pica_ws_strips(batch < 2 ? 0 : 1, n, pieces);
        } else {
            pica_ws_strips_end();
            s->used = 0;
        }
        return;
    }
    port_strip_n = port_strip_i = 0;
    if (batch != BATCH_END) {
        const int k = batch % 5 - 2, kv = batch / 5 - 2;
        if (s->gl && !s->gltex && !(s->gltex = port_gl_map_texture(s->pic, s->stride, s->pw, s->ph))) s->gl = 0;
        if (s->gl) strips(s, k, kv);
        else upload(s, k, kv);
        return;
    }
    /* the game's pixels back, only where a strip went (the rest of its window was never touched: putting it all back
       made every texture cache cell of it look written, a cost a 3DS feels) */
    static u16 buf[256 * 288];
    for (int i = 0; i < s->nup; i++) {
        const int ri = s->up[i].ri, du = s->up[i].du, dw = s->up[i].dw, j0 = s->up[i].j0, j1 = s->up[i].j1;
        if (!s->saved[ri]) continue;
        Rect *r = &s->r[ri];
        int dup = 0;   /* (the same strip twice: k = +-1 and +-2 can share one) */
        for (int q = 0; q < i; q++)
            dup |= s->up[q].ri == ri && s->up[q].du == du && s->up[q].dw == dw && s->up[q].j0 == j0
                   && s->up[q].j1 == j1;
        if (dup) continue;
        for (int j = j0; j < j1; j++)
            memcpy(buf + (size_t)(j - j0) * (dw / 2), &s->save[ri][j * r->w + du / 2], (size_t)dw);
        RECT rc = { (s16)(r->x + du / 2), (s16)(r->y + j0), (s16)(dw / 2), (s16)(j1 - j0) };
        LoadImage(&rc, (u32 *)buf);
    }
    for (int i = 0; i < s->n; i++) s->saved[i] = 0;
    s->used = 0;
}

#include "ws_heap.h"
#include "ws_topdown_gen.inc"

/* room for a packet at NEXT_PRIM */
static char *prim(int size)
{
    char *p = NEXT_PRIM;
    NEXT_PRIM += size;
    return p;
}
static void link_prim(u32 *ot, char *p)          /* addPrim: keeps the packet's length byte */
{
    *(u32 *)p = (*(u32 *)p & 0xFF000000u) | (*ot & 0xFFFFFF);
    *ot = (*ot & 0xFF000000u) | ((u32)(uintptr_t)p & 0xFFFFFF);
}

/* The frame inside the picture.  The game clamps its camera so the 4:3 view stays inside the map picture, so at a
   map edge the wide frame ran up to `pad` columns past the picture (black).  While the scene draws
   (drawGameplayScene: port_ws_topdown_begin after the lighting, port_ws_topdown_end before the pause menu, fades and
   HUD), everything the scene draws moves dx columns: the objects through the GTE (gte.c port_gte_dx, added to every
   RTPS / RTPT screen X, so their own culls see the moved position), the map through its packets below.  dx puts the
   wide frame's edge on the picture's edge; a picture narrower than the wide frame (but at least 4:3 wide) is centred.
   The game's camera, logic and 4:3 picture are untouched; message boxes (2D packets) stay put, except a balloon that
   follows its speaker (below); the pause menu, fades and HUD come after port_ws_topdown_end.  The culls
   (port_ws_cull, PORT_WSX) keep pad + |dx| columns, so what enters from the far edge is there.  dx follows the camera
   of the frame being drawn: picture column c lies at screen x K - SCREEN_ORIGIN_X + c, with K and the picture width
   taken from the previous map draw (the room's map must have drawn in the previous scene draw, else dx = 0). */
extern int port_gte_dx, port_gte_dy;              /* runtime/gte.c */
extern int port_zoom_top, port_zoom_bot;          /* shims/gpu.c (--zoom-out) */
extern int port_ws_frame_rows(void);              /* shims/gpu.c: the frame buffer's rows (256 PAL) */
static int td_seq, td_hook_seq = -100, td_K, td_T, td_pw, td_ph, td_dx, td_dy, td_cull = -1, td_slack;
/* Before a top-down room is drawn: moves the view so that the wide picture shows more map. */
void port_ws_topdown_begin(void)
{
    int pad = port_widescreen, dx = 0, dy = 0;
    if (td_cull < 0) td_cull = port_ws_cull;
    td_seq++;
    if (pad > 0 && td_cull > 0 && td_hook_seq == td_seq - 1) {
        int L0 = td_K - *(const s16 *)port_ram_ptr(0x1F800176u), pw = td_pw;   /* picture column 0, 4:3 frame px */
        if (pw >= 320 + 2 * pad) {
            if (L0 > -pad) dx = -pad - L0;
            else if (L0 + pw < 320 + pad) dx = 320 + pad - (L0 + pw);
        } else if (pw >= 320) dx = (320 - pw) / 2 - L0;
        if (dx > pad + td_slack) dx = pad + td_slack;   /* (td_slack: a trimmed picture, port_ws_overhead_map) */
        if (dx < -pad - td_slack) dx = -pad - td_slack;
        /* --zoom-out: the same up and down.  The game keeps its own rows inside the picture; the rows over and under
           them ([-top, rows + bot) of the frame) are the picture's too, the frame moved dy rows at its top / bottom
           edge (a picture shorter than that frame: its top on the frame's top) */
        if (port_zoom_top | port_zoom_bot) {
            int T0 = td_T - *(const s16 *)port_ram_ptr(0x1F800186u), ph = td_ph;   /* picture row 0, frame row */
            int top = -port_zoom_top, bot = port_ws_frame_rows() + port_zoom_bot;
            if (T0 > top) dy = top - T0;
            else if (T0 + ph < bot) dy = bot - (T0 + ph);
            if (T0 + dy > top) dy = top - T0;
        }
    }
    td_dx = dx;
    td_dy = dy;
    port_gte_dx = dx;
    port_gte_dy = dy;
    if (td_cull > 0) port_ws_cull = td_cull + (dx < 0 ? -dx : dx);
}
/* After a top-down room is drawn: puts the view back. */
void port_ws_topdown_end(void) { port_gte_dx = port_gte_dy = 0; }
/* fixes.txt drawObject, around drawObjectSprite: the autumn Dwarf Village's foreground balloons are cut-outs that end at
   the picture's right edge, so past it a character's shadow (type 0x19) lay on top of the balloon the drawn margin goes
   on with (three dark pixels with Tombi in the corner by the fence).  From that balloon's top row down a shadow ends at
   the edge too: its POLY_FT4 packets (x0 y0 at +8, then 8 bytes per corner: x y u v) are cut there. */
#define TGD_BALLOON_TOP 389               /* picture row */
static char *shadow_from;
/* Notes where the shadow's drawing packets start. */
void port_ws_shadow_begin(void) { shadow_from = NEXT_PRIM; }
/* Moves the shadow's packets with the map in top-down rooms. */
void port_ws_shadow_end(int type)
{
    if (type != 0x19 || port_widescreen <= 0 || td_hook_seq < td_seq - 1 || !l_ok || TGL_TABS[l_t].runs != TGD_RUNS) return;
    int edge = td_K - *(const s16 *)port_ram_ptr(0x1F800176u) + td_pw + td_dx;
    int top = td_T - *(const s16 *)port_ram_ptr(0x1F800186u) + td_dy;
    for (u8 *b = (u8 *)shadow_from; b < (u8 *)NEXT_PRIM; b += 0x28) {
        s16 *xy = (s16 *)(b + 8);         /* corner c: xy[c * 4], xy[c * 4 + 1]; its u: b[12 + c * 8] */
        if (xy[9] - top <= TGD_BALLOON_TOP) continue;
        int r = xy[4] > xy[0], l = !r, over = xy[r * 4] - edge;     /* the right-hand column's corners: r, r + 2 */
        if (over <= 0) continue;
        if (xy[l * 4] >= edge) over = xy[r * 4] - xy[l * 4];        /* all of it past the edge: nothing left */
        for (int c = r; c < 4; c += 2) {
            u8 *u = &b[12 + c * 8];
            xy[c * 4] = (s16)(xy[c * 4] - over);
            *u = (u8)(*u > b[12 + (c ^ 1) * 8] ? *u - over : *u + over);
        }
    }
}
/* fixes.txt drawMessageBox: a balloon that follows its speaker (openMessageBox's anim, +0x2E, nonzero: the game
   places it from the speaker's world position each frame) moves with the scene, so the tail stays on the speaker */
int port_ws_balloon_dx(const void *o) { return *(const s16 *)((const char *)o + 0x2E) ? port_gte_dx : 0; }
/* Vertical shift for a speech balloon in a top-down room. */
int port_ws_balloon_dy(const void *o) { return *(const s16 *)((const char *)o + 0x2E) ? port_gte_dy : 0; }

/* fixes.txt, at the end of the map draw (inside its `o->b6b != 0`): n = the game's SPRT count, row_off = picture row
   of tile row 0 (PAL -24: topdownBuildMapStrip's `(v / w) * 32 - 24`; USA / JP 0).  The game's packets are the last
   0xC + n * 0x20 bytes before NEXT_PRIM: DR_MODE (0xC), then n times SPRT (0x14) + DR_MODE (0xC). */
void port_ws_overhead_map(void *o, int n, int row_off)
{
    static int said;
    int pad = port_widescreen;
    if (pad <= 0 || !port_ws_cull || n < 1 || n > MAXR) return;
    char *first = NEXT_PRIM - (0xC + n * 0x20);
    int dx = td_dx, dy = td_dy;
    for (int i = 0; i < n; i++)
        if ((rd32((u8 *)first + 0x10 + i * 0x20) >> 24) != 0x65) return;
    for (int i = 0; i < n; i++) {                   /* the frame inside the picture: the map moves with the objects */
        *(s16 *)(first + 0x14 + i * 0x20) = (s16)(*(s16 *)(first + 0x14 + i * 0x20) + dx);
        *(s16 *)(first + 0x16 + i * 0x20) = (s16)(*(s16 *)(first + 0x16 + i * 0x20) + dy);
    }
    {   /* The 3DS (and PORT_WS_NO_WINDOWS=1 on a PC to see it): not the windows beside the game's.  Its wide frame
           is 40 columns a side, of which the game's window has 32 already; the two more windows were three map
           uploads into the same VRAM a frame, each a texture decode there (Baccus at 30 vblank/s, 22 ms a frame
           decoding, on an Old 3DS) */
        static int no_windows = -1;
        if (no_windows < 0) {
            const char *e = getenv("PORT_WS_NO_WINDOWS");
            no_windows = e && *e == '1';
        }
        if (no_windows) return;
    }
    port_ot_mark_fn = mark;
    const u8 *tim = *(const u8 **)port_ram_ptr(0x1F800394u),
             *map = *(const u8 **)port_ram_ptr(0x1F800390u);
    if (!tim || !map) return;
    if (rd32(tim) != 0x10 || (rd32(tim + 4) & 0xF) != 9 || rd32(tim + 8) != 0x20C) return;   /* 8 bpp TIM with CLUT */
    int pw = rd16(tim + 0x21C) * 2, ph = rd16(tim + 0x21E), width_tiles = rd16(map) >> 2;
    int stride = width_tiles * 32;
    if (pw < 64 || ph < 64 || stride < pw || stride > pw + 64
        || (port_is_ram_ptr(tim) && !port_is_ram_ptr(tim + 0x220 + (size_t)stride * ph - 1))) return;
    const u8 *pic = tim + 0x220;
    int gen = tg_room();                             /* ws_topdown_gen.inc: previews, 0 unless approved / asked for */
    td_slack = 0;
    if (gen == TG_TRIM) {
        /* the game's camera stops with the 4:3 view's edge on the padded width, a column or two past the picture */
        int w = tg_trim(tim, pic, stride, pw, ph);
        if (w < pw) {
            pw = w;
            td_slack = 2;
        }
    }

    const u8 *obj = (const u8 *)o;
    int d30 = *(const int *)(obj + 0x30), d34 = *(const int *)(obj + 0x34), b0f = (signed char)obj[0x0F];
    int tile_x = (s16)(d30 >> 5), tile_y = (s16)((unsigned)d34 >> 5);        /* topdownBuildVisibleTileList */
    if (tile_x > 0) tile_x--;
    if (tile_y > 0) tile_y--;

    Slot *s = &slots[slot_next];                    /* (a slot whose list was never drawn has saved nothing) */
    for (int i = 0; i < MAXR; i++) s->saved[i] = 0;
    memset(s->up, 0, sizeof s->up);
    s->nup = 0;
    s->n = n;
    s->used = 0;
    s->pic = pic;
    s->stride = stride;
    s->pw = pw;
    s->ph = ph;
    s->px0 = tile_x * 32;
    s->py0 = tile_y * 32 + row_off;
    const u8 *sp0 = (const u8 *)first + 0xC;
    int X = (s16)rd16(sp0 + 8), Y = (s16)rd16(sp0 + 10), ww = 0, wh = 0;
    for (int i = 0; i < n; i++) {
        const u8 *sp = (const u8 *)first + 0xC + i * 0x20, *dm = sp + 0x14;
        u32 e1 = rd32(dm + 4);
        if ((rd32(sp + 4) >> 24) != 0x65 || (e1 >> 24) != 0xE1 || ((e1 >> 7) & 3) != 1) return;   /* 8 bpp SPRTs */
        Rect *r = &s->r[i];
        int u = sp[12], v = sp[13], w = rd16(sp + 16), h = rd16(sp + 18);
        if ((u | w) & 1 || u + w > 256 || v + h > 256 || (w / 2) * h > (int)(sizeof s->save[0] / 2)) return;
        r->x = (e1 & 15) * 64 + u / 2;
        r->y = ((e1 >> 4) & 1) * 256 + v;
        r->w = w / 2;
        r->h = h;
        r->ex = (s16)rd16(sp + 8) - X;
        r->ey = (s16)rd16(sp + 10) - Y;
        if (r->ex < 0 || r->ey < 0 || r->y + h > 512) return;
        if (r->ex + w > ww) ww = r->ex + w;
        if (r->ey + h > wh) wh = r->ey + h;
    }
    s->ww = ww;
    s->wh = wh;
    /* the window the game uploaded must be the picture at (px0, py0): its first row in VRAM, where it lies inside */
    {
        const u16 *v = port_vram();
        Rect *r = &s->r[0];
        int ok = 1, row = s->py0;
        if (row >= 0 && row < ph && s->px0 >= 0 && s->px0 + r->w * 2 <= pw)
            ok = !memcmp(v + r->y * 1024 + r->x, pic + (size_t)row * stride + s->px0, (size_t)r->w * 2);
        if (!ok) {
            if (!said++)
                port_printf("[ws] top-down map: VRAM window is not picture (%d, %d); side strips off\n", s->px0,
                            s->py0);
            return;
        }
    }
    td_K = X - dx - s->px0 + *(const s16 *)port_ram_ptr(0x1F800176u);
    td_T = Y - td_dy - s->py0 + *(const s16 *)port_ram_ptr(0x1F800186u);
    td_pw = pw;
    td_ph = ph;
    td_hook_seq = td_seq;

    /* the game's own window past the picture's right / bottom edge holds the wrapped next row (or what follows the
       picture): never seen on 4:3, where the camera stops at the edge, but inside the wide strips.  Cut it there. */
    for (int i = 0; i < n; i++) {
        Rect *r = &s->r[i];
        u8 *sp = (u8 *)first + 0xC + i * 0x20;
        int over = s->px0 + r->ex + r->w * 2 - pw, pr = s->py0 + r->ey, h = rd16(sp + 18);
        if (over > 0) {
            int w = r->w * 2 - ((over + 1) & ~1);
            *(u16 *)(sp + 16) = (u16)(w > 0 ? w : 0);
        }
        if (pr + h > ph) *(u16 *)(sp + 18) = (u16)(ph - pr > 0 ? ph - pr : 0);
    }

    /* a picture narrower than the wide frame, with a generated margin: the side windows upload from the widened
       picture (the game's own window is the picture itself; dx still centres the picture, so both margins show the
       same width) */
    int margin_cols = 0, own_pw = pw;               /* margin columns per side, the picture's own width */
    if ((gen == TG_MARGIN || gen == TG_TABLE || (gen == TG_TRIM && tgl_max(pw, ph))) && pw >= 320
        && pw < 320 + 2 * pad) {
        /* TG_MARGIN generates up to TG_MAXM columns (21:9); a wider frame takes the room's drawn table, if any
           (a TG_TRIM picture has only its table) */
        int need = ((320 + 2 * pad - pw + 1) / 2 + 1) & ~1, tab = gen != TG_MARGIN || need > TG_MAXM;
        int maxm = tab ? tgl_max(pw, ph) : TG_MAXM;
        if (!maxm) tab = 0, maxm = TG_MAXM;
        if (need > maxm) need = maxm;
        const u8 *e = tab ? tgl_extend(tim, pic, stride, pw, ph, need) : tg_extend(tim, pic, stride, pw, ph, need);
        if (e) {
            s->pic = e;
            s->px0 += need;
            pw += 2 * need;
            s->stride = s->pw = pw;
            margin_cols = need;
        }
    }

    /* the batches: the window moved k widths, each SPRT clipped to the wide frame [-pad, 320 + pad) and the picture */
    /* --zoom-out: the rows over / under the frame [-top, rows + bot) are windows moved kv heights up / down */
    int ytop = -port_zoom_top, ybot = port_ws_frame_rows() + port_zoom_bot, kvmax = port_zoom_top | port_zoom_bot ? 2 : 0;
    char *packets[2 + 25 * (1 + 2 * MAXR)];
    int packet_count = 0, any = 0;
    for (int kv = -kvmax; kv <= kvmax; kv++)
    for (int k = -2; k <= 2; k++) {
        if (!k && !kv && !margin_cols) continue;    /* k = 0 (margin only): the right margin inside the game's window */
        int mark_at = -1;
        for (int i = 0; i < n; i++) {
            Rect *r = &s->r[i];
            int sx0 = X + r->ex + k * ww, a = sx0, b = sx0 + r->w * 2;
            int pic_col = s->px0 + r->ex + k * ww;                   /* picture column of sx0 */
            if (a < -pad) a = -pad;
            if (b > 320 + pad) b = 320 + pad;
            if (a < sx0 - pic_col) a = sx0 - pic_col;                /* picture column 0 */
            if (b > sx0 - pic_col + pw) b = sx0 - pic_col + pw;
            if (!k && !kv && a < sx0 - pic_col + margin_cols + own_pw) a = sx0 - pic_col + margin_cols + own_pw;
            a = sx0 + ((a - sx0) & ~1);
            b = sx0 + ((b - sx0 + 1) & ~1);
            if (b - a < 2) continue;
            int j0 = 0, j1 = r->h, pr = s->py0 + r->ey + kv * wh, sy0 = Y + r->ey + kv * wh;
            if (pr + j0 < 0) j0 = -pr;
            if (pr + j1 > ph) j1 = ph - pr;
            if (kv) {                                /* only the rows of the frame */
                if (sy0 + j0 < ytop) j0 = ytop - sy0;
                if (sy0 + j1 > ybot) j1 = ybot - sy0;
            }
            if (j1 <= j0) continue;
            if (mark_at < 0) {
                char *m = prim(12);
                ((u32 *)m)[0] = 2u << 24;
                ((u32 *)m)[1] = OT_MARK;
                ((u32 *)m)[2] = (u32)(slot_next * 32 + (kv + 2) * 5 + k + 2);
                packets[packet_count++] = m;
                mark_at = packet_count;
            }
            int q = s->nup++;
            s->up[q].k = k;
            s->up[q].kv = kv;
            s->up[q].ri = i;
            s->up[q].du = a - sx0;
            s->up[q].dw = b - a;
            s->up[q].j0 = j0;
            s->up[q].j1 = j1;
            const char *game_sprt = first + 0xC + i * 0x20;
            {
                const u32 e1 = rd32((const u8 *)game_sprt + 0x14 + 4);
                const u16 clut = rd16((const u8 *)game_sprt + 14);
                s->up[q].tx = (int)(e1 & 15) * 64;
                s->up[q].ty = (int)((e1 >> 4) & 1) * 256;
                s->up[q].u = ((const u8 *)game_sprt)[12] + (a - sx0);
                s->up[q].v = ((const u8 *)game_sprt)[13] + j0;
                s->up[q].cx = (clut & 63) * 16;
                s->up[q].cy = (clut >> 6) & 511;
            }
            char *dm = prim(12), *sp = prim(0x14);
            memcpy(dm, game_sprt + 0x14, 12);
            memcpy(sp, game_sprt, 0x14);
            *(s16 *)(sp + 8) = (s16)a;
            *(s16 *)(sp + 10) = (s16)(sy0 + j0);
            sp[12] = (u8)(sp[12] + (a - sx0));
            sp[13] = (u8)(sp[13] + j0);
            *(u16 *)(sp + 16) = (u16)(b - a);
            *(u16 *)(sp + 18) = (u16)(j1 - j0);
            packets[packet_count++] = dm;
            packets[packet_count++] = sp;
            any = 1;
        }
    }
    if (!any) return;
    char *m = prim(12);
    ((u32 *)m)[0] = 2u << 24;
    ((u32 *)m)[1] = OT_MARK;
    ((u32 *)m)[2] = (u32)(slot_next * 32 + BATCH_END);
    packets[packet_count++] = m;
    {   /* the pica backend takes the strips into its own slots (one per side: windows one width away only) */
        extern int port_renderer;
        int far = 0;
        for (int q = 0; q < s->nup; q++) far |= s->up[q].k < -1 || s->up[q].k > 1 || s->up[q].kv;
        static int vram_way = -1;
        if (vram_way < 0) {
            const char *e = getenv("PORT_WS_VRAM_STRIPS");
            vram_way = e && *e == '1';
        }
        /* (PORT_WS_VRAM_STRIPS=1: the VRAM way, to compare on a PC) */
        s->pica = port_renderer == 2 && !far && !vram_way;
        /* (a texture pack recognises pictures by their uploads: it keeps the VRAM way) */
        s->gl = port_gpu_be == &port_gpu_gl && !port_texpack_on && !vram_way;
        s->gltex = 0;
    }
    s->used = 1;
    slot_next = (slot_next + 1) % SLOTS;
    /* link so that packets[0] runs first and the last marker runs just before the game's own map packets */
    u32 *ot = (u32 *)(CURRENT_OT + 0xC90) + b0f;
    for (int i = packet_count - 1; i >= 0; i--) link_prim(ot, packets[i]);
}
