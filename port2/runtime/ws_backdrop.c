/* --widescreen: side strips of the pre-rendered backdrops of fixed-camera rooms (docs/PORT.md "Widescreen", "Room
 * picture strips", "More rooms with picture strips"): AREA02 s5, "Small Strange Room" (this file, approved, on by
 * default) and the previews in ws_backdrop_rooms.inc (the ROOMS table below; off until the user approves each).
 *
 * That room's background is one 320x224 8 bpp picture (stone wall, brick arch, the carved face door, ivy at both
 * sides, the cobbled floor) drawn as two sprites (256 + 64 columns, pages 128 / 256 x 0, CLUT 128,511) at frame row
 * 16; nothing of it exists past the 4:3 columns, so the wide frame showed the clear colour (grey) beside it.
 * shims/gpu.c calls port_ws_backdrop when it meets the left sprite of the picture while the wide plane is on and fills
 * the strips of the wide copy before the game draws the picture itself, so everything the game draws on top (drums,
 * actors, boxes) stays on top.  Identity without --widescreen and in every other room (the sprite signature and the
 * room are both checked).  The approved rooms are on by default with --widescreen (AREA02 s5 since 2026-11-14,
 * AREA05 s1/s3, AREA02 s1 and AREA19 s1 since 2026-11-15, AREA11 s2, AREA09 s5 and AREA09 s3 since 2026-11-16);
 * `--ws-backdrop off` disables them, `--ws-backdrop on` takes every room of the table (the previews too),
 * `--ws-backdrop-rooms A:S,...` exactly those rooms, `--ws-backdrop mirror` AREA02 s5's first preview (the picture
 * mirrored at its edge); also PORT_WS_BACKDROP=1 (approved) / 2 (mirror) / 3 (every room) (not in the wasm2c build,
 * which has no environment).
 *
 * AREA08 s1 / s3 (Baccus Pier, ws_backdrop_pier.inc): approved by the user, on by default since 2026-11-17.
 *
 * The redraw (build_redraw) is drawn by code, the way shims/gfx_es.c makes its Spanish graphics: nothing of the
 * picture is copied or mirrored and no pixels are shipped.  The tables below hold coordinates only (the brick bond,
 * the floor line, where to sample); every colour comes from the user's picture in VRAM at run time:
 *   - colour ramps (dark to light, 32 quantile bins) sampled from the picture's brick faces, mortar, floor, ivy
 *     leaves, and the per-course tone of the bricks next to each edge;
 *   - the room is a box: both strips are its side walls in perspective (vanishing point and horizon measured from the
 *     picture, see "the side walls in perspective" below), laid with the picture's bond (18-row courses, 27-column
 *     bricks, half bond) in wall coordinates, so courses get taller, bricks wider and the mortar lines diverge from
 *     the vanishing point towards the viewer; every brick with its own tone, bevel (lit top-left, shadowed
 *     bottom-right), grain (value noise), stains and the odd crack, laid out by a hash of its course / index (no copy
 *     of the picture's bricks); the right wall on the plane of the picture's slanted face (its foot continues the
 *     line from the room corner through the vanishing point), the left one from a corner behind the trunk;
 *   - the room's light measured on the picture ("the room's light" below), gently: the walls a little darker towards
 *     the viewer (at most 14 %) and at the foot's corner; the floor at the picture's lateral falloff (a line fitted per
 *     side, at most 1/8 darker than at the edge) with a soft contact line at the walls' foot; the ivy too; then
 *     balance(): per region (wall, floor, ivy) the strip's luminance next to the join mapped onto the mean and spread
 *     of the picture's 40 columns next to the edge, so the strips are as light and as contrasted as the room there
 *     (the user: "far too dark");
 *   - the floor up to the side wall's foot, streaky value noise in floor coordinates (perspective) over the floor
 *     ramp;
 *   - no roots: the user rejected every generated root ("never draw roots again"), so the left strip is side wall,
 *     floor and ivy only; the picture's own root ends at its edge, where the edge ivy comes down to the floor over it;
 *   - ivy grown as stems: a fringe hanging from the top of the side wall, curtains (long stems that sway and branch,
 *     spaced along the wall, thicker near the corner), climbers from the wall's foot, and a mass next to each edge as
 *     deep as the picture's own ivy on that row so the join closes; leaves sized by the wall's scale where they hang
 *     relative to the edge's (bigger towards the viewer); every leaf drawn one by one (a tapered ellipse at one of 16
 *     angles, lit top-left, rim shadow), back leaves darker first, front leaves lighter last, and the wall shadowed
 *     under the leaves;
 *   - the three columns next to the picture blended with its edge column; every pixel quantised to the nearest colour
 *     the picture itself uses (the room's 8 bpp CLUT).
 * Deterministic: integers only (no floating point, no libm), fixed seeds and position hashes, and never two random
 * draws in one argument list (gcc on i386 evaluates arguments right to left, clang / wasm2c left to right); a
 * structure depends on where it is, not on the strip width, so a 21:9 / 32:9 strip starts with the same columns as
 * the 16:9 one and goes on with new content (no repeat).  The same code gives the same strips on i386, x86-64 and the
 * wasm2c build.
 *
 * Standalone check / iteration (WS_BACKDROP_MAIN): PORT_WS_BACKDROP_DUMP=FILE writes the picture (raw, 320x224
 * little-endian 15-bit colours, then 320x224 bytes: 1 where a piece drawn again over the player is opaque) during a
 * run; then
 *   cc -O2 -DWS_BACKDROP_MAIN port2/runtime/ws_backdrop.c -o /tmp/wsb && /tmp/wsb FILE PAD OUT.ppm
 * writes the picture with both strips. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef WS_BACKDROP_MAIN
#include "port_runtime.h"
#endif
#include "ws_heap.h"
#ifdef WS_BACKDROP_MAIN
#include "ws_heap.c"
#endif

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
static int ws_need_grab(void);
static int ws_need_pr_take(void);
static int ws_need_en_take(void);
static int ws_need_tw_take(void);
static int ws_need_mm_take(void);
static int ws_need_im_take(void);
static int ws_need_ic_take(void);
static int ws_need_ck_take(void);
static int ws_need_lk_build(void);
static int ws_need_is_build(void);
static int ws_need_is_build_up(void);
static int ws_need_main(void);
static int ws_need_tw_main(void);
static int ws_need_im_main(void);
static int ws_need_tw_build(void);
static int ws_need_mm_build(void);
static int ws_need_im_gen(void);
static int ws_need_ic_gen(void);
static int ws_need_ck_gen(void);
static int ws_need_build_redraw(void);
static int ws_need_build_mirror(void);
static int ws_need_gen_a5(void);
static int ws_need_gen_bt(void);
static int ws_need_gen_cb(void);
static int ws_need_gen_cv(void);
static int ws_need_gen_en(void);
static int ws_need_gen_gr(void);
static int ws_need_gen_hl(void);
static int ws_need_gen_kt(void);
static int ws_need_gen_lf(void);
static int ws_need_gen_pr(void);
static int ws_need_gen_rw(void);
static int ws_need_gen_st(void);
static int ws_need_gen_th(void);
static int ws_need_gen_up(void);
static int ws_need_gen_vb(void);

/* The finished strips, kept per room (ws_cache.h, docs/PORT.md "Widescreen strips cache"): a generation happens once,
   the next visit (or the next session, from ws_cache/) takes them from the cache.  WS_GEN_VERSION: bump it when a
   generator's output changes (the build stamp of this file goes into the key too, so a rebuilt generator never takes
   the strips of an older one).  The key's sum is a hash of every input the generator reads (the picture and the
   layers next to it); a result is kept only when its generation ran to the end (no heap failure, not all zero). */
#define WS_GEN_VERSION 33u
#ifndef WS_BACKDROP_MAIN
#include "ws_cache.h"
/* Returns a number made from this file's build date and time, so strips cached by another build are not
   reused. */
static unsigned wsc_version(void)
{
    static unsigned v;
    if (!v) {
        static const char stamp[] = __DATE__ " " __TIME__;
        v = ws_cache_hash(2166136261u ^ WS_GEN_VERSION, stamp, sizeof stamp) | 1;
    }
    return v;
}
/* Loads a room's finished strips from the cache; returns 0 when they have to be drawn. */
static int wsc_get(const char *tag, int area, int sec, int pad, u32 sum, u32 flags, const WsCPart *p, int np)
{
    WsCKey k = { tag, area, sec, pad, sum, flags, wsc_version() };
    return ws_cache_get(&k, p, np);
}
/* Saves a room's finished strips in the cache. */
static void wsc_put(const char *tag, int area, int sec, int pad, u32 sum, u32 flags, const WsCPart *p, int np)
{
    WsCKey k = { tag, area, sec, pad, sum, flags, wsc_version() };
    const u8 *b = (const u8 *)p[0].p;
    size_t i = 0;
    if (ws_heap_failed || !b) return;
    while (i < p[0].n && !b[i]) i++;
    if (i < p[0].n) ws_cache_put(&k, p, np);
}
/* Adds bytes to the hash that identifies a cached strip. */
static u32 wsc_hash(u32 h, const void *p, size_t n) { return ws_cache_hash(h, p, n); }
#else
typedef struct { void *p; size_t n; } WsCPart;
/* Loads a room's finished strips from the cache; this variant is for builds without ws_cache.c. */
static int wsc_get(const char *tag, int area, int sec, int pad, u32 sum, u32 flags, const WsCPart *p, int np)
{
    (void)tag;
    (void)area;
    (void)sec;
    (void)pad;
    (void)sum;
    (void)flags;
    (void)p;
    (void)np;
    return 0;
}
/* Saves a room's finished strips; this variant is for builds without ws_cache.c. */
static void wsc_put(const char *tag, int area, int sec, int pad, u32 sum, u32 flags, const WsCPart *p, int np)
{
    (void)tag;
    (void)area;
    (void)sec;
    (void)pad;
    (void)sum;
    (void)flags;
    (void)p;
    (void)np;
}
/* Adds bytes to a hash (own copy for builds without ws_cache.c). */
static u32 wsc_hash(u32 h, const void *p, size_t n)
{
    const u8 *b = (const u8 *)p;
    for (size_t i = 0; i < n; i++) h = (h ^ b[i]) * 16777619u;
    return h;
}
#endif


#define PW 320
#define PH 224

static u16 (*pic)[PW];                 /* the picture as 15-bit colours */
static u8 (*pic_ov)[PW];               /* 1: an opaque texel of a piece drawn again over the player (Room.over) */
static int shown_gl;                    /* the OpenGL renderer draws the frames (it samples a stretched quad's texture
                                           otherwise than the software one: gen_th's th_shown) */
#ifndef WS_BACKDROP_MAIN
/* --ws-as-gl (main.c): make the strips as the OpenGL renderer shows them while another renderer runs (the Steam
   patcher's headless pre-generation of ws_cache/ for a game then played with --renderer gl: the same keys and files) */
int port_ws_as_gl;
extern int port_gpu_is_gl(void);                          /* shims/gpu.c */
static int ws_gl(void) { return port_gpu_is_gl() || port_ws_as_gl; }
#endif
static u16 *strip;
static int strip_pad;
static u32 strip_sum;
/* 1: the approved rooms (default); --ws-backdrop off = 0, mirror = 2, on = 3 (main.c) */
int port_ws_backdrop_on = 1;
static int enabled = -1;                /* 0 off, 1 the approved rooms, 2 mirror (AREA02 s5), 3 every room */

/* Red part of a 15-bit colour (0-31). */
static int r5(u16 c) { return c & 31; }
/* Green part of a 15-bit colour (0-31). */
static int g5(u16 c) { return (c >> 5) & 31; }
/* Blue part of a 15-bit colour (0-31). */
static int b5(u16 c) { return (c >> 10) & 31; }
/* Tells whether a 15-bit colour is one of the ivy's greens. */
static int is_ivy(u16 c)
{
    int r = r5(c),
        g = g5(c),
        b = b5(c);
    return g >= r + 2 && g >= b + 2;
}

/* ================================================================== mode 2: the first preview (mirror) */
static int pingpong(int i, int n)
{
    i %= 2 * n;
    return i < n ? i : 2 * n - 1 - i;
}
#define BAND 56
#define IVY 24
#define MFLOOR 176
/* Reads the picture m pixels in from its left or right edge, with the row held inside the picture. */
static u16 at(int side, int y, int m)
{
    if (y < 0) y = 0;
    if (y >= PH) y = PH - 1;
    return pic[y][side ? PW - 1 - m : m];
}
/* Fills the side strips by mirroring the picture's edges. */
static void build_mirror(int pad)
{
    if (!ws_need_build_mirror()) return;
    for (int side = 0; side < 2; side++)
        for (int y = 0; y < PH; y++)
            for (int d = 1; d <= pad; d++) {
                u16 c = at(side, y, pingpong(d - 1, BAND));
                if (y < MFLOOR) {
                    int k = (d - 1) / IVY,
                        sy = y - 5 * (k % 3) - 4;
                    u16 l = sy >= 0 ? at(side, sy, pingpong(d - 1 + IVY / 2, IVY)) : 0;
                    if (sy >= 0 && is_ivy(l)) c = l;
                }
                strip[(size_t)y * 2 * pad + (side ? pad + (d - 1) : pad - d)] = c;
            }
}

/* ================================================================== mode 1: the redraw */
typedef struct { int r, g, b; } Rgb;
#define NRAMP 32
typedef struct { Rgb bin[NRAMP]; int ok; } Ramp;

/* --- integer helpers (all arithmetic below is on ints; no floating point anywhere) */
static int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
/* floor: a / b rounded towards minus infinity */
static int fdiv(int a, int b)
{
    int q = a / b;
    if ((a % b != 0) && ((a < 0) != (b < 0))) q--;
    return q;
}
/* Remainder that is never negative, for tiling to the left of 0. */
static int fmodi(int a, int b) { return a - fdiv(a, b) * b; }
/* a 32-bit hash of three integers (the position hashes) */
static u32 hash3(int a, int b, int c)
{
    u32 h = 0x9E3779B9u ^ (u32)a * 0x85EBCA6Bu;
    h ^= h >> 15;
    h += (u32)b * 0xC2B2AE35u;
    h ^= h >> 13;
    h *= 0x27D4EB2Fu;
    h += (u32)c * 0x165667B1u;
    h ^= h >> 16;
    h *= 0x85EBCA6Bu;
    h ^= h >> 13;
    return h;
}
typedef struct { u32 s; } Rng;
/* xorshift32 */
static u32 rnd(Rng *r)
{
    u32 x = r->s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return r->s = x ? x : 0x6D2B79F5u;
}
static int rndi(Rng *r, int n) { return n > 0 ? (int)((rnd(r) >> 8) % (u32)n) : 0; }         /* 0..n-1 */
static int rndr(Rng *r, int a, int b) { return a + rndi(r, b - a + 1); }                        /* a..b */
/* a generator seeded by a position hash */
static Rng rng_at(int a, int b, int c)
{
    Rng r;
    r.s = hash3(a, b, c) | 1;
    rnd(&r);
    rnd(&r);
    return r;
}

/* value noise 0..255 at (x, y) in pixels, cells sx x sy pixels, smoothstep blend */
static int noise(int x, int y, int sx, int sy, int seed)
{
    int fx = fdiv((x + 4096) * 256, sx),
        fy = fdiv((y + 4096) * 256, sy);
    int ix = fx >> 8,
        iy = fy >> 8,
        tx = fx & 255,
        ty = fy & 255;
    int a = hash3(ix, iy, seed) & 255,
        b = hash3(ix + 1, iy, seed) & 255;
    int c = hash3(ix, iy + 1, seed) & 255,
        d = hash3(ix + 1, iy + 1, seed) & 255;
    tx = tx * tx * (768 - 2 * tx) / 65536;
    ty = ty * ty * (768 - 2 * ty) / 65536;
    {
        int top = a * 256 + (b - a) * tx,
            bot = c * 256 + (d - c) * tx;
        return (top * 256 + (bot - top) * ty) >> 16;
    }
}

/* Brightness of a colour, 0-255. */
static int lum(Rgb c) { return (c.r * 3 + c.g * 6 + c.b) / 10; }
/* Turns a 15-bit colour into 8 bits per channel. */
static Rgb rgb15(u16 c)
{
    Rgb o = { r5(c) << 3, g5(c) << 3, b5(c) << 3 };
    return o;
}
/* Blends two colours; t = 0 gives a, 256 gives b. */
static Rgb mix(Rgb a, Rgb b, int t)
{
    Rgb o = { a.r + (b.r - a.r) * t / 256, a.g + (b.g - a.g) * t / 256, a.b + (b.b - a.b) * t / 256 };
    return o;
}
/* a magnified read of 4 x 4 texels t[row][column] at the fractions (fx, fy) (0..255) between the middle four: the
   Catmull-Rom cubic sharpened against the cubic B-spline of the same texels (3 CR - 2 BS, an unsharp mask in one
   pass), each channel kept inside the middle four texels' range.  Where a side wall running towards the viewer shows
   a texel over several strip columns and rows, this gives smooth tones and outlines that stay crisp and straight
   along any direction, instead of the texels as squares (the user's call: the walls must not show pixels). */
static void up_w(int t, int *w)
{
    long long one = 1 << 24,
              a = (long long)t << 16,
              b = (long long)t * t << 8,
              c = (long long)t * t * t;
    long long cr[4] = { (-c + 2 * b - a) / 2, (3 * c - 5 * b + 2 * one) / 2, (-3 * c + 4 * b + a) / 2, (c - b) / 2 },
              bs[4] = { (one - 3 * a + 3 * b - c) / 6, (3 * c - 6 * b + 4 * one) / 6, (-3 * c + 3 * b + 3 * a + one) / 6,
                        c / 6 };
    for (int i = 0; i < 4; i++) w[i] = (int)((3 * cr[i] - 2 * bs[i]) / 65536);
    w[t < 128 ? 1 : 2] += 256 - (w[0] + w[1] + w[2] + w[3]);
}
/* Enlarges a 4x4 block of pixels at a sub-pixel position with a sharp filter, held between the nearest
   colours. */
static Rgb up_sharp(Rgb (*t)[4], int fx, int fy)
{
    int wx[4], wy[4], v[3] = { 0, 0, 0 },
        lo[3] = { 255, 255, 255 },
        hi[3] = { 0, 0, 0 };
    Rgb o;
    up_w(fx, wx);
    up_w(fy, wy);
    for (int j = 0; j < 4; j++)
        for (int i = 0; i < 4; i++) {
            int w = wx[i] * wy[j],
                c[3] = { t[j][i].r, t[j][i].g, t[j][i].b };
            for (int k = 0; k < 3; k++) {
                v[k] += c[k] * w;
                if (i >= 1 && i <= 2 && j >= 1 && j <= 2) {
                    if (c[k] < lo[k]) lo[k] = c[k];
                    if (c[k] > hi[k]) hi[k] = c[k];
                }
            }
        }
    o.r = clampi((v[0] + 32768) >> 16, lo[0], hi[0]);
    o.g = clampi((v[1] + 32768) >> 16, lo[1], hi[1]);
    o.b = clampi((v[2] + 32768) >> 16, lo[2], hi[2]);
    return o;
}
/* a rectified texture (its lines are rows and columns; w x h, the columns going round when wrap) cleaned for a
   magnified read: each texel the median (by luminance; one of the five texels) along the direction the texture varies
   less in around it (5 x 5), so a line stays and is made straight and a texel-wide irregularity, which the read would
   draw several strip texels large, goes.  A strong detail without a direction (from `keep` a difference) stays. */
static void dir_median(const Rgb *src, Rgb *dst, int w, int h, int wrap, int keep)
{
#define DM_AT(jj, cc) src[(size_t)clampi(jj, 0, h - 1) * w + (wrap ? fmodi(cc, w) : clampi(cc, 0, w - 1))]
    for (int j = 0; j < h; j++)
        for (int c = 0; c < w; c++) {
            int gv = 0,
                gh = 0,
                l[5], id[5], vert;
            dst[(size_t)j * w + c] = src[(size_t)j * w + c];
            for (int dj = -2; dj <= 2; dj++)
                for (int dc = -2; dc <= 2; dc++) {
                    int a = lum(DM_AT(j + dj, c + dc));
                    if (dj < 2) gv += abs(lum(DM_AT(j + dj + 1, c + dc)) - a);
                    if (dc < 2) gh += abs(lum(DM_AT(j + dj, c + dc + 1)) - a);
                }
            if ((gv < gh ? gv : gh) * 3 >= (gv > gh ? gv : gh) * 2 && gv + gh > 40 * keep) continue;
            vert = gv < gh;
            for (int d = 0; d < 5; d++) {
                l[d] = lum(vert ? DM_AT(j + d - 2, c) : DM_AT(j, c + d - 2));
                id[d] = d;
            }
            for (int a = 1; a < 5; a++) /* (sorted by luminance, then by place: a total order) */
                for (int b = a; b > 0 && l[id[b]] < l[id[b - 1]]; b--) {
                    int t = id[b];
                    id[b] = id[b - 1];
                    id[b - 1] = t;
                }
            dst[(size_t)j * w + c] = vert ? DM_AT(j + id[2] - 2, c) : DM_AT(j, c + id[2] - 2);
        }
#undef DM_AT
}
/* the same read for a surface that is mostly grain (dark iron): where the 4 x 4 texels hold no feature (their
   luminances within UP_FLAT) the grain is not drawn large but smoothed away (the cubic B-spline alone); a feature (a
   rivet, a seam; from UP_FEAT) is read sharp; between the two, a blend.  *flat (0..256) says how much was smoothed:
   the caller puts a grain of the strip's own texel size there. */
#define UP_FLAT 26
#define UP_FEAT 64
/* Enlarges a 4x4 block like up_sharp, with weights that follow the local detail; reports how flat the block
   is. */
static Rgb up_adapt(Rgb (*t)[4], int fx, int fy, int *flat)
{
    long long one = 1 << 24;
    int w[2][4], v[3] = { 0, 0, 0 },
        lo = 255,
        hi = 0,
        k;
    Rgb o, sharp;
    for (int a = 0; a < 2; a++) {
        long long f = a ? fy : fx,
                  x = f << 16,
                  b = f * f << 8,
                  c = f * f * f;
        w[a][0] = (int)((one - 3 * x + 3 * b - c) / 6 / 65536);
        w[a][1] = (int)((3 * c - 6 * b + 4 * one) / 6 / 65536);
        w[a][2] = (int)((-3 * c + 3 * b + 3 * x + one) / 6 / 65536);
        w[a][3] = (int)(c / 6 / 65536);
        w[a][1] += 256 - (w[a][0] + w[a][1] + w[a][2] + w[a][3]);
    }
    for (int j = 0; j < 4; j++)
        for (int i = 0; i < 4; i++) {
            int ww = w[0][i] * w[1][j],
                l = lum(t[j][i]);
            v[0] += t[j][i].r * ww;
            v[1] += t[j][i].g * ww;
            v[2] += t[j][i].b * ww;
            if (l < lo) lo = l;
            if (l > hi) hi = l;
        }
    o.r = (v[0] + 32768) >> 16;
    o.g = (v[1] + 32768) >> 16;
    o.b = (v[2] + 32768) >> 16;
    k = clampi((hi - lo - UP_FLAT) * 256 / (UP_FEAT - UP_FLAT), 0, 256);
    *flat = 256 - k;
    if (!k) return o;
    sharp = up_sharp(t, fx, fy);
    return mix(o, sharp, k);
}
/* Multiplies a colour's brightness by k/256. */
static Rgb scale(Rgb a, int k)
{
    Rgb o = { a.r * k / 256, a.g * k / 256, a.b * k / 256 };
    return o;
}

/* --- ramps: the samples sorted by (luminance, colour) - a total order, so any qsort gives the same bins */
static u32 (*samp);
static int nsamp;
/* qsort order for the colour samples: by brightness, then by colour. */
static int samp_cmp(const void *a, const void *b)
{
    u32 x = *(const u32 *)a,
        y = *(const u32 *)b;
    return x < y ? -1 : x > y;
}
/* Adds a picture colour to the sample list used to build a ramp. */
static void samp_add(u16 c) { if (nsamp < PW * PH) samp[nsamp++] = (u32)lum(rgb15(c)) << 16 | (c & 0x7FFF); }
/* Sorts the collected samples into a dark-to-light colour ramp and empties the list. */
static void ramp_make(Ramp *rp)
{
    memset(rp, 0, sizeof *rp);
    if (nsamp < NRAMP) {
        nsamp = 0;
        return;
    }
    qsort(samp, (size_t)nsamp, sizeof samp[0], samp_cmp);
    for (int i = 0; i < NRAMP; i++) {
        int a = (int)((long long)nsamp * i / NRAMP),
            b = (int)((long long)nsamp * (i + 1) / NRAMP),
            n = b - a;
        Rgb s = { 0, 0, 0 };
        for (int j = a; j < b; j++) {
            Rgb c = rgb15((u16)samp[j]);
            s.r += c.r;
            s.g += c.g;
            s.b += c.b;
        }
        rp->bin[i].r = s.r / n;
        rp->bin[i].g = s.g / n;
        rp->bin[i].b = s.b / n;
    }
    rp->ok = 1;
    nsamp = 0;
}
/* t 0..255 (dark..light), clamped */
static Rgb ramp(const Ramp *rp, int t)
{
    int p = clampi(t, 0, 255) * (NRAMP - 1),
        i = p / 255,
        f = (p % 255) * 256 / 255;
    return i >= NRAMP - 1 ? rp->bin[NRAMP - 1] : mix(rp->bin[i], rp->bin[i + 1], f);
}

/* --- the picture's geometry (coordinates only).  Strip coordinates: X = 1..pad columns past the edge (outwards),
   picture column = -X (left) or 319 + X (right); the wall planes next to both edges are the back wall. */
#define COURSE 18           /* course height (mortar rows 13 + 18k) */
#define COURSE0 13
#define MORTAR 2
#define BRICK 27            /* brick length incl. the joint */
#define FLOOR 176           /* first floor row at the wall foot */
#define VPX16 (172 * 16)    /* the vanishing point (x 16) and the camera's focal length, see "the side walls" below */
#define VPY16 (85 * 16)
#define FOC16 (320 * 16)
/* X of the first joint, even / odd courses */
static const int JOINT_EVEN[2] = { 5, 4 },
                 JOINT_ODD[2] = { 19, 18 };
static int pcol(int side, int X) { return side ? PW - 1 + X : -X; }      /* X <= 0: inside the picture */
static u16 picx(int side, int X, int y)
{
    int x = clampi(pcol(side, X), 0, PW - 1);
    return pic[clampi(y, 0, PH - 1)][x];
}

static Ramp R_wall, R_floor, R_ivy;
static Rgb C_mortar, C_stem, C_gap;
static int course_tone[2][14];          /* mean tone (ramp index 0..255) of the bricks next to each edge, per course */
static int (*floor_tone)[PH];           /* the floor's row tone next to each edge */
static int (*edge_ivy)[PH];             /* 0..256: share of ivy texels in the 6 columns at the edge (+-2 rows) */
static int (*edge_depth)[PH];           /* how far (columns) the picture's ivy reaches in from the edge on that row */
static int (*edge_tone)[PH];            /* the tone (on R_ivy) of the picture's ivy at the edge on that row */
static int side_k[2];                   /* light of each side wall against the back wall (x 256) */
/* the floor's light: L(|f|) = a - b (|f| - 1), fitted per side on |f| 0.6..1.15 */
static int floor_fit[2][2];
static u8 lum_tone[256];                /* luminance -> tone on R_floor */
/* mean luminance and its standard deviation (x 16) of the picture's 40 columns next to each edge: wall, floor, ivy */
static int pic_lum[2][3], pic_dev[2][3];
enum { REG_WALL, REG_FLOOR, REG_IVY, REG_NONE };

/* Tells whether a colour is clearly green (leaves). */
static int green(u16 c)
{
    Rgb k = rgb15(c);
    return k.g >= k.r + 16 && k.g >= k.b + 16;
}
/* Tells whether a colour leans to green. */
static int greenish(u16 c)
{
    Rgb k = rgb15(c);
    return k.g >= k.r + 8 && k.g >= k.b + 8;
}
/* Tells whether a colour leans to brown (stems, wood). */
static int brownish(u16 c)
{
    Rgb k = rgb15(c);
    return k.r >= k.b + 16 && k.g < k.r + 8;
}
/* Tells whether a colour belongs to the stone wall: mid brightness and not green. */
static int wall_px(u16 c)
{
    Rgb k = rgb15(c);
    int l = lum(k);
    return !greenish(c) && l >= 40 && l < 150 && k.r >= k.b;
}

/* tone (0..255 on R_wall) of colour c: the ramp bin nearest in luminance */
static int tone_of(const Ramp *rp, Rgb c)
{
    int l = lum(c),
        best = 0,
        best_d = 1 << 30;
    for (int t = 0; t < 256; t += 4) {
        int d = lum(ramp(rp, t)) - l;
        d = d < 0 ? -d : d;
        if (d < best_d) {
            best_d = d;
            best = t;
        }
    }
    return best;
}

/* integer square root, bit by bit */
static int isqrt_i(int v)
{
    int root = 0,
        bit = 1 << 30;
    if (v <= 0) return 0;
    while (bit > v) bit >>= 2;
    while (bit) {
        if (v >= root + bit) {
            v -= root + bit;
            root = (root >> 1) + bit;
        } else root >>= 1;
        bit >>= 2;
    }
    return root;
}

/* Measures the picture's stone wall, mortar, ivy and floor, and keeps their colours for the redrawn strips. */
static void analyse(void)
{
    /* brick faces: the wall beside the arch on both sides (no ivy, no mortar, no roots) */
    for (int y = 0; y < FLOOR; y++) {
        int t = fmodi(y - COURSE0, COURSE);
        if (t < MORTAR + 1 || t > COURSE - 2) continue;
        for (int x = 24; x < 60; x++) if (y < 122 && wall_px(pic[y][x])) samp_add(pic[y][x]);
        for (int x = 262; x < 292; x++) if (y > 40 && wall_px(pic[y][x])) samp_add(pic[y][x]);
    }
    ramp_make(&R_wall);
    /* mortar: the darkest texels of the left wall's mortar rows */
    for (int k = 0; k < 6; k++)
        for (int x = 26; x < 58; x++) {
            u16 c = pic[COURSE0 + COURSE * (k + 1)][x];
            if (!greenish(c)) samp_add(c);
        }
    {
        Ramp m;
        ramp_make(&m);
        C_mortar = m.ok ? m.bin[NRAMP / 4] : (Rgb){ 40, 32, 30 };
    }
    /* floor */
    for (int y = 186; y < PH; y++) {
        for (int x = 30; x < 90; x++) samp_add(pic[y][x]);
        for (int x = 250; x < 300; x++) samp_add(pic[y][x]);
    }
    ramp_make(&R_floor);
    /* ivy leaves: the green texels at both edges */
    for (int y = 0; y < 200; y++)
        for (int x = 0; x < 40; x++) {
            if (green(pic[y][x])) samp_add(pic[y][x]);
            if (green(pic[y][PW - 1 - x])) samp_add(pic[y][PW - 1 - x]);
        }
    ramp_make(&R_ivy);
    /* stems: dark non-green texels among the left ivy; gaps between leaves: the darkest greens */
    for (int y = 0; y < 120; y++)
        for (int x = 0; x < 30; x++) {
            u16 c = pic[y][x];
            Rgb k = rgb15(c);
            if (!greenish(c) && lum(k) < 60 && k.r >= k.b) samp_add(c);
        }
    {
        Ramp m;
        ramp_make(&m);
        C_stem = m.ok ? m.bin[NRAMP / 2] : (Rgb){ 56, 40, 32 };
    }
    C_gap = R_ivy.ok ? R_ivy.bin[0] : (Rgb){ 16, 24, 8 };
    /* per-course tone of the visible bricks next to each edge */
    for (int side = 0; side < 2; side++)
        for (int k = 0; k < 14; k++) {
            int top = COURSE0 + COURSE * (k - 1) + MORTAR + 1,
                n = 0,
                s = 0;
            for (int y = top; y < top + COURSE - MORTAR - 2 && y < FLOOR; y++) {
                if (y < 0) continue;
                for (int x = 0; x < 56; x++) {
                    int px = side ? 300 - x : 20 + x;
                    u16 c = pic[y][px];
                    if (px < 0 || px >= PW || (side == 0 && px > 58) || (side == 1 && px < 262)) continue;
                    if (wall_px(c) && !brownish(c)) {
                        s += lum(rgb15(c));
                        n++;
                    }
                }
            }
            course_tone[side][k] = n > 30 ? s / n : -1;
        }
    for (int side = 0; side < 2; side++) {
        int last = -1;
        for (int k = 0; k < 14; k++) if (course_tone[side][k] >= 0) last = course_tone[side][k];
        for (int k = 13; k >= 0; k--) {
            if (course_tone[side][k] >= 0) last = course_tone[side][k];
            else course_tone[side][k] = last;
        }
        for (int k = 0; k < 14; k++) {
            Rgb c = { course_tone[side][k], course_tone[side][k], course_tone[side][k] };
            course_tone[side][k] = R_wall.ok ? tone_of(&R_wall, c) : 128;
        }
    }
    /* floor row tones next to each edge, and the edge ivy profile */
    for (int side = 0; side < 2; side++)
        for (int y = 0; y < PH; y++) {
            int s = 0,
                n = 0,
                g = 0,
                gn = 0,
                depth = 0;
            for (int x = 6; x < 60; x++) {
                u16 c = picx(side, -x, y);
                if (!greenish(c)) {
                    s += lum(rgb15(c));
                    n++;
                }
            }
            floor_tone[side][y] = n ? s / n : 80;
            for (int dy = -2; dy <= 2; dy++)
                for (int x = 0; x < 6; x++) {
                    gn++;
                    if (greenish(picx(side, -x, y + dy)) || lum(rgb15(picx(side, -x, y + dy))) < 28) g++;
                }
            edge_ivy[side][y] = g * 256 / gn;
            for (int x = 0, miss = 0; x < 80 && miss < 6; x++) {
                if (greenish(picx(side, -x, y))) {
                    depth = x + 1;
                    miss = 0;
                } else miss++;
            }
            edge_depth[side][y] = depth;
            {
                /* the mean luminance of the greens around the edge -> edge_tone */
                int ivy_sum = 0,
                    ivy_n = 0;
                for (int dy = -3; dy <= 3; dy++)
                    for (int x = 0; x < 8; x++) {
                        u16 c = picx(side, -x, y + dy);
                        if (greenish(c)) {
                            ivy_sum += lum(rgb15(c));
                            ivy_n++;
                        }
                    }
                {
                    Rgb c = { ivy_n ? ivy_sum / ivy_n : 60, ivy_n ? ivy_sum / ivy_n : 60,
                              ivy_n ? ivy_sum / ivy_n : 60 };
                    edge_tone[side][y] = ivy_n ? tone_of(&R_ivy, c) : -1;
                }
            }
        }
    for (int side = 0; side < 2; side++)
        for (int y = 0; y < PH; y++) {
            Rgb c = { floor_tone[side][y], floor_tone[side][y], floor_tone[side][y] };
            if (y >= FLOOR) floor_tone[side][y] = R_floor.ok ? tone_of(&R_floor, c) : 128;
        }
    /* the side walls' light: the picture's one wall face turned sideways (x 298-301, between the mortar rows) against
       the back wall beside it (x 284-291); the left wall a little darker still, in the tree's shade */
    {
        static const int rows[3][2] = { { 127, 138 }, { 147, 156 }, { 166, 174 } };
        int side_sum = 0,
            side_n = 0,
            back_sum = 0,
            back_n = 0;
        for (int i = 0; i < 3; i++)
            for (int y = rows[i][0]; y < rows[i][1]; y++) {
                for (int x = 298; x < 302; x++) {
                    side_sum += lum(rgb15(pic[y][x]));
                    side_n++;
                }
                for (int x = 284; x < 292; x++) {
                    back_sum += lum(rgb15(pic[y][x]));
                    back_n++;
                }
            }
        side_k[1] = clampi(side_sum * 256 / side_n * back_n / (back_sum ? back_sum : 1), 160, 256);
        side_k[0] = side_k[1] * 15 / 16;
    }
    /* the floor's light across the room: a line through its luminance against |f| (0.6..1.15, rows 186-223, no ivy),
       per side; past the edge the strip follows that line (the pool of light fading towards the side walls) */
    for (int side = 0; side < 2; side++) {
        long long n = 0,
                  sf = 0,
                  sl = 0,
                  sff = 0,
                  sfl = 0;
        for (int y = 186; y < PH; y++)
            for (int x = 0; x < PW; x++) {
                int f = ((x * 16 + 8 - VPX16) * 256) / (y * 16 + 8 - VPY16),
                    l;
                if ((side ? f : -f) < 154 || (side ? f : -f) > 294 || greenish(pic[y][x])) continue;
                f = f < 0 ? -f : f;
                l = lum(rgb15(pic[y][x]));
                n++;
                sf += f;
                sl += l;
                sff += (long long)f * f;
                sfl += (long long)f * l;
            }
        if (n > 100 && n * sff - sf * sf != 0) {
            /* slope x 256 = num * 256 / den */
            long long den = n * sff - sf * sf,
                      num = n * sfl - sf * sl;
            /* L(256) = mean + slope (256 - mean f) */
            int b = (int)(-num * 256 / den);
            int a = (int)((sl * 256 + (long long)b * sf) / (n * 256)) - b;
            floor_fit[side][0] = clampi(a, 50, 140);
            floor_fit[side][1] = clampi(b, 0, 120);
        } else {
            floor_fit[side][0] = 85;
            floor_fit[side][1] = 40;
        }
    }
    for (int l = 0; l < 256; l++) {
        Rgb c = { l, l, l };
        lum_tone[l] = (u8)(R_floor.ok ? tone_of(&R_floor, c) : l);
    }
    /* the brightness the strips are matched to: the picture's 40 columns next to each edge, per region (ivy: the green
       texels; floor: rows 196-223; wall: the rest of rows 4-169, on the left above the root, rows 4-121) */
    for (int side = 0; side < 2; side++) {
        int sum[3] = { 0, 0, 0 },
            n[3] = { 0, 0, 0 };
        long long sq[3] = { 0, 0, 0 };
        for (int X = -39; X <= 0; X++)
            for (int y = 0; y < PH; y++) {
                u16 c = picx(side, X, y);
                int r = greenish(c) ? REG_IVY
                        : y >= 196 ? REG_FLOOR
                        : y >= 4 && y < (side ? 170 : 122) ? REG_WALL
                        : REG_NONE;
                if (r != REG_NONE) {
                    int l = lum(rgb15(c));
                    sum[r] += l;
                    sq[r] += l * l;
                    n[r]++;
                }
            }
        for (int r = 0; r < 3; r++) {
            pic_lum[side][r] = n[r] ? sum[r] * 16 / n[r] : 0;
            pic_dev[side][r] = n[r] ? isqrt_i((int)((sq[r] * 256 - (long long)sum[r] * sum[r] * 256 / n[r]) / n[r]))
                                    : 0;
        }
    }
}

/* --- the canvas of one strip: X = 1..pad, y = 0..CVH-1: the picture's rows and the 16 under them (the letterbox's, for
   sr_zrows) */
#define CVH (PH + 16)
static Rgb *cv;
static u8 *occ;                         /* occ: leaf coverage (for the wall's shadow) */
static int cw;
/* Returns the canvas pixel at column X (from 1) and row y, or 0 outside it. */
static Rgb *px_at(int X, int y) { return (X >= 1 && X <= cw && y >= 0 && y < CVH) ? &cv[(size_t)y * cw + X - 1] : 0; }
/* Writes a canvas pixel when it is inside. */
static void put(int X, int y, Rgb c)
{
    Rgb *p = px_at(X, y);
    if (p) *p = c;
}

/* --- the side walls in perspective.  The room is a box: at the right edge the back wall turns towards the viewer
   (the narrow face at x 297-302 whose mortar lines slant down-right from the back wall's rows 121 / 139 / 157 / 176 to
   the lit front face's rows 124 / 143.5 / 163 / 181), and both strips are the room's side walls, receding towards the
   camera.  Measured: the back wall is frontal (the same mortar rows at both edges); the front face's courses are 19.5
   rows against the back wall's 18 (scale 1.083) and each of its mortar rows lies on the line from a back-wall row
   through the horizon at row 85 (124 = 85 + 1.083 * (121 - 85), 143.5, 163 alike); a least-squares fit of the slanted
   face's mortar slopes (0.33 / 0.65 / 0.75 / 0.8 at rows 122 / 141 / 160 / 178) puts the vanishing point at x 173, the
   door's axis is x 160: VP = (172, 85).  The right side wall starts at the front face's plane (scale 1.083 at the
   picture's edge), the left one at the back wall's (the tree hides that corner).  A wall pixel at strip column X has
   the scale s = (D + X - 1/2) / D (D: the corner's distance from the VP), its back-wall height yb = 85 + (y - 85) /
   (s * kc), and its place along the wall U = F (1 - 1 / s) / kc (focal length F 320 px): bricks get wider, courses
   taller and their mortar lines diverge from the VP as the wall comes towards the viewer; verticals stay vertical. */
/* the side wall's plane: the room corner's column (x 16; scale 1 there, on the back wall's foot row) and the strip
   column's distance from the VP.  Right: the corner at x 296.5 (the dark vertical line where the back wall meets the
   narrow slanted face; the slanted face's foot runs from (296.5, 176) through the VP, and the dark ivy-covered wall
   beside the pillar, x 315-319, ends on the floor on the same line: rows 190 / 193 at x 315 / 319), so the pillar's
   lit front face (x 303-314) stands out of that wall.  Left: the corner hidden behind the trunk (bricks of the back
   wall show from x 22), at x 19.5, where the room's mirror of the right corner about the door's axis (x 23.5) would
   be too; its foot passes x 0 at row 187.6, under the ivy that drapes onto the floor down to row ~194 there. */
static const int CORNER16[2] = { 19 * 16 + 8, 296 * 16 + 8 };
/* Distance from the vanishing point to the room's corner on one side, in 1/16 pixel. */
static int DC16(int side) { return side ? CORNER16[1] - VPX16 : VPX16 - CORNER16[0]; }
/* column centre */
static int DE16(int side, int X) { return side ? (PW - 1) * 16 + 8 + X * 16 - VPX16 : VPX16 - 8 + X * 16; }
/* per strip column 0..cw+1: scale (x 256), U (back-wall px x 16) */
static int *S256, *WU16;
/* Perspective scale of canvas column X. */
static int s_at(int X) { return S256[clampi(X, 0, cw + 1)]; }
/* the ivy's size: as the picture's own at the edge, growing outwards */
static int ivy_s(int X) { return s_at(X) * 256 / s_at(1); }
/* Precomputes the perspective scale and wall position of every canvas column on one side. */
static void persp_cols(int side)
{
    for (int X = 0; X <= cw + 1; X++) {
        int s = DE16(side, X) * 256 / DC16(side);
        S256[X] = s;
        WU16[X] = (int)((long long)(s - 256) * FOC16 / s);
    }
}
/* screen row (x 16) of back-wall height yb16 at column X, and back-wall height (x 16) of screen row y16 */
static int wall_y16(int side, int X, int yb16)
{
    (void)side;
    return VPY16 + (int)((long long)(yb16 - VPY16) * s_at(X) / 256);
}
/* Turns a screen row into the row of the undistorted wall at column X, in 1/16 pixel. */
static int wall_yb16(int side, int X, int y16)
{
    (void)side;
    return VPY16 + (int)((long long)(y16 - VPY16) * 256 / s_at(X));
}
#define FOOT16 (FLOOR * 16 - 8)                            /* the back wall's foot: between rows 175 and 176 */
static int foot_y16(int side, int X) { return wall_y16(side, X, FOOT16); }
static int foot_y(int side, int X) { return (foot_y16(side, X) + 8) / 16; }   /* first floor row of the column */
/* strip column of a place U16 along the wall (the inverse of WU16) */
static int X_of_U(int side, int U16)
{
    int u = U16;
    if (u > FOC16 * 15 / 16) u = FOC16 * 15 / 16;
    {
        int s = (int)((long long)256 * FOC16 / (FOC16 - u));
        return (int)(((long long)s * DC16(side) / 256 - DE16(side, 0)) / 16);
    }
}

/* --- the room's light (measured on the picture).  One soft pool from above the camera, centred on the door: the floor
   is brightest on the door's axis (luminance 130 at floor lateral f = 0, f = (x - 172) / (y - 85)) and falls to ~82 at
   |f| 1.2 near both edges, lateral only (rows of equal f keep their tone from row 186 to 223); the back wall the same
   (130 by the arch, 50-65 by the edges, 30-40 under the edge ivy); faces turned to the camera are lit most (the
   pillar's front face, 80, brighter than the back wall beside it, 57), faces turned sideways less (the slanted face of
   the right wall, ~0.7 of the back wall next to it).  The wall beside the pillar (x 315-319) lies in the pillar's
   shadow (~30); the left edge is dark under the tree.  Corners and the wall's foot are darker (the back wall's mortar
   row over the floor, rows 174-175, is its darkest).  The first strips followed all of that (the pillar's / the
   trunk's shadow by the edges, dark under the top ivy, a dark foot, a steep falloff) and the user found them "far too
   dark"; now only a gentle falloff and a soft foot are kept, and balance() sets the level.
   wall_light: the side wall's light (x 256) at strip column X, row y (foot16: its foot, 1/16 px) */
static int wall_light(int side, int X, int y, int foot16)
{
    int s = s_at(X),
        k = side_k[side];
    /* a gentle falloff towards the viewer (<= 14 %) */
    k = k * (256 - clampi((s - 256) * 40 / 256, 0, 36)) / 256;
    {
        /* height over the foot (1/16 px), scale */
        int up = foot16 - (y * 16 + 8),
            sc = s / 16;
        /* the foot's corner, soft */
        if (up < 2 * sc) k = k * 208 / 256;
        else if (up < 4 * sc) k = k * 236 / 256;
    }
    return k;
}

/* Draws the stone wall and the floor in perspective on one side's strip. */
static void draw_wall(int side)
{
    for (int X = 1; X <= cw; X++) {
        int U = WU16[X],
            dU = WU16[X + 1] - WU16[X],
            foot16 = foot_y16(side, X);
        int jw = dU > 16 ? dU : 16;                                         /* a joint is at least a column wide */
        for (int y = 0; y < CVH; y++) {
            int yb = wall_yb16(side, X, y * 16 + 8);
            if (yb >= FOOT16) break;
            /* course k, t in it */
            int k = fdiv(yb - COURSE0 * 16, COURSE * 16),
                t = yb - COURSE0 * 16 - k * COURSE * 16;
            int odd = k & 1,
                j0 = odd ? JOINT_ODD[side] : JOINT_EVEN[side];
            int base = course_tone[side][clampi(k + 1, 0, 13)];
            /* brick n, u in it */
            int n = fdiv(U - j0 * 16, BRICK * 16),
                u = U - j0 * 16 - n * BRICK * 16;
            u32 h = hash3(side * 1000 + k, n, 17);
            int w = (BRICK + (int)(h >> 24) % 3 - 1) * 16;                  /* bricks a column longer or shorter */
            Rgb c;
            if (t < MORTAR * 16 || u < jw || u >= w) {                           /* mortar */
                int m = noise(U, yb, 48, 32, 5) - 128;
                c = mix(C_mortar, ramp(&R_wall, 0), 64 + m / 4);
            } else {
                int tone = base + (int)(h & 63) - 32;
                int bt = t - MORTAR * 16,
                    bh = (COURSE - MORTAR) * 16;
                /* screen-left / -right edge of the brick */
                int lo = side ? u - jw : w - u,
                    hi = side ? w - u : u - jw;
                tone += noise(U + n * 112, yb, 96, 64, 11 + side) / 5 - 25;     /* mottling */
                tone += noise(U, yb, 32, 32, 13) / 8 - 16;                       /* grain */
                /* stain */
                if ((h >> 8 & 7) == 0) {
                    int st = noise(U, yb, 80, 48, 29);
                    if (st > 150) tone -= (st - 150) / 2;
                }
                /* bevel: lit top edge */
                if (bt < 16) tone += 34;
                else if (bt < 32) tone += 14;
                if (bt >= bh - 16) tone -= 42;
                else if (bt >= bh - 32) tone -= 18;
                if (lo < jw) tone += 20;                                         /* lit left edge, shadowed right */
                if (hi < jw) tone -= 34;
                else if (hi < 2 * jw) tone -= 12;
                if ((h >> 12 & 15) == 0) {                                       /* a crack: a dark diagonal hairline */
                    int cx = (int)(h >> 16 & 15) + 4,
                        cy = (int)(h >> 20 & 7) + 3,
                        uu = u / 16,
                        tt = bt / 16;
                    if ((uu - cx) == (tt - cy) / 2 && tt >= cy && tt < cy + 8) tone -= 60;
                }
                c = ramp(&R_wall, tone);
            }
            put(X, y, scale(c, wall_light(side, X, y, foot16)));
        }
    }
}

/* the floor between the side wall's foot and the frame, in perspective: its light from the picture's floor (the
   lateral profile, carried on past the edge with its own slope), streaks across (rows of constant depth stay
   horizontal), slabs and pebbles scaled with the distance (texture coordinates at the scale of picture row 200), and
   the wall's foot darker (the contact shadow, a few rows, wider towards the viewer) */
static int floor_lum(int side, int f256)                   /* |f| x 256 -> luminance */
{
    /* L = a - b (|f| - 1) */
    int a = floor_fit[side][0],
        b = floor_fit[side][1];
    return clampi(a - b * (f256 - 256) / 256, 40, 140);
}
static int sr_at(int x, int y, Rgb *c);                  /* (ws_backdrop_rooms2.inc) */
static void draw_floor(int side)
{
    for (int X = 1; X <= cw; X++) {
        int foot16 = foot_y16(side, X),
            fy = foot_y(side, X),
            x16 = pcol(side, X) * 16 + 8,
            sc = s_at(X);
        for (int y = fy < 0 ? 0 : fy; y < CVH; y++) {
            int dy = y * 16 + 8 - VPY16;
            if (dy < 16) dy = 16;
            int fu = (int)((long long)(x16 - VPX16) * 115 * 16 / dy) + 8192,
                fv = 115 * 115 * 256 / dy;
            int f256 = (int)((long long)(x16 - VPX16) * 256 / dy);
            if (f256 < 0) f256 = -f256;
            int e256 = (int)((long long)(pcol(side, 0) * 16 + 8 - VPX16) * 256 / dy),
                le, lf;
            if (e256 < 0) e256 = -e256;
            /* the edge's light, this column's */
            le = floor_lum(side, e256);
            lf = floor_lum(side, f256);
            /* at most 1/8 darker than the edge */
            if (lf < le - le / 8) lf = le - le / 8;
            int tone = lum_tone[lf];
            tone += noise(fu, fv, 13 * 16, 2 * 16, 31 + side) / 2 - 64;              /* streaks */
            tone += noise(fu, fv, 5 * 16, 2 * 16, 37) / 4 - 32;                      /* slabs */
            tone += noise(X, y, 1, 1, 41) / 10 - 12;                                  /* grain */
            tone += noise(fu, fv, 3 * 16, 16, 43) / 5 - 25;                           /* pebbles: short light dashes */
            {
                /* rows below the foot, at the corner's scale */
                int dn = (y * 16 + 8 - foot16) * 256 / sc;
                Rgb c = ramp(&R_floor, tone);
                sr_at(pcol(side, X), y, &c);           /* the picture's own floor, quilted (sr_floor) */
                /* a soft contact line at the foot */
                if (dn < 16) c = scale(c, 200);
                else if (dn < 32) c = scale(c, 232);
                put(X, y, c);
            }
        }
    }
}

/* --- ivy */
typedef struct { short x16, y16; u8 rx, ry, ang, tone, layer; } Leaf;
static Leaf *leaves;
static int nleaves, capleaves;
/* Adds an ivy leaf to the list to draw, when it is near the canvas. */
static void leaf_add(int x16, int y16, int rx, int ry, int ang, int tone, int layer)
{
    if (x16 < -64 || x16 > (cw + 6) * 16 || y16 < -64 || y16 > (CVH + 4) * 16) return;
    if (nleaves == capleaves) {
        int n = capleaves ? capleaves * 2 : 4096;
        Leaf *l = realloc(leaves, (size_t)n * sizeof *l);
        if (!l) return;
        leaves = l;
        capleaves = n;
    }
    Leaf *l = &leaves[nleaves++];
    l->x16 = (short)x16;
    l->y16 = (short)y16;
    l->rx = (u8)rx;
    l->ry = (u8)ry;
    l->ang = (u8)(ang & 15);
    l->tone = (u8)clampi(tone, 0, 255);
    l->layer = (u8)layer;
}
static const int COS16[16] = { 256, 237, 181, 98, 0, -98, -181, -237, -256, -237, -181, -98, 0, 98, 181, 237 };
static const int SIN16[16] = { 0, 98, 181, 237, 256, 237, 181, 98, 0, -98, -181, -237, -256, -237, -181, -98 };
/* one leaf: a tapered ellipse (rx along its axis, ry across, 1/16 px; the tip at +u is narrower), lit from the top
   left, the far rim darker; mode 0 = shadow mask only (occ), 1 = draw */
static int cur_side;                                       /* the strip being drawn */
static void leaf_draw(const Leaf *l, int mode)
{
    int c = COS16[l->ang],
        s = SIN16[l->ang],
        rx = l->rx,
        ry = l->ry,
        R = (rx > ry ? rx : ry) / 16 + 2;
    int X0 = l->x16 / 16,
        Y0 = l->y16 / 16;
    for (int py = Y0 - R; py <= Y0 + R; py++)
        for (int X = X0 - R; X <= X0 + R; X++) {
            int dx = X * 16 + 8 - l->x16,
                dy = py * 16 + 8 - l->y16;
            int u = (dx * c + dy * s) / 256,
                v = (dy * c - dx * s) / 256;
            int ryu = ry * (256 - 80 * u / (rx + 1)) / 256;                 /* taper towards the tip */
            if (ryu < 4) continue;
            long long q = (long long)u * u * 256 / (rx * rx) + (long long)v * v * 256 / (ryu * ryu);
            if (q > 256) continue;
            if (mode == 0) {
                if (X >= 1 && X <= cw && py >= 0 && py < CVH) occ[(size_t)py * cw + X - 1] = 1;
                continue;
            }
            int tone = l->tone - (dx + dy) * 3 / 2;                         /* light from the top left */
            if (q > 150 && dx + dy > 0) tone -= 50;                          /* the far rim */
            if (q < 40 && dx + dy < 0) tone += 18;                           /* the sheen */
            tone += (int)(hash3(X, py, l->x16) & 31) - 16;                  /* the painted grain */
            {
                int k = wall_light(cur_side, clampi(X, 1, cw), py, (PH + 64) * 16) * 256
                        / (side_k[cur_side] ? side_k[cur_side] : 256);
                /* the room's light on the leaves too */
                put(X, py, scale(ramp(&R_ivy, tone), clampi(k * 9 / 8, 120, 256)));
            }
        }
}
static void stem_line(int x0, int y0, int x1, int y1, Rgb c)      /* 1/16 px endpoints */
{
    int ax = x0 / 16,
        ay = y0 / 16,
        bx = x1 / 16,
        by = y1 / 16;
    int dx = bx > ax ? bx - ax : ax - bx,
        dy = by > ay ? by - ay : ay - by,
        sx = ax < bx ? 1 : -1,
        sy = ay < by ? 1 : -1,
        e = dx - dy;
    for (int i = 0; i < 400; i++) {
        put(ax, ay, c);
        if (ax == bx && ay == by) break;
        {
            int e2 = 2 * e;
            if (e2 > -dy) {
                e -= dy;
                ax += sx;
            }
            if (e2 < dx) {
                e += dx;
                ay += sy;
            }
        }
    }
}

/* density of the ivy at (X, y): the edge's own ivy carried a little way out, falling off */
static int edge_dens(int side, int X, int y)
{
    int yy = clampi(y, 0, PH - 1),
        d = edge_depth[side][yy],
        e = edge_ivy[side][yy],
        reach;
    /* the ivy down to the floor over the picture's root, cut at the edge */
    if (side == 0 && y >= 112 && y < 202) {
        if (d < 12) d = 12;
        if (e < 236) e = 236;
    }
    reach = 3 + d * 3 / 4 + noise(0, y, 1, 11, 61 + side) * (4 + d / 3) / 256;       /* ragged boundary */
    if (X > reach) return 0;
    return e * (reach - X + 2) / (reach + 2);
}

/* a stem growing from (x16, y16) in 1/16 px: dir 1 hangs (down), -1 climbs (up); drift = 1/16 px per row */
static void grow(int side, Rng *r, int x16, int y16, int dir, int len, int drift, int spread0, int spread1, int dens,
                 int depth, Rgb sc)
{
    int px = x16,
        py = y16;
    for (int i = 0; i < len; i++) {
        int t = i * 256 / (len + 1),
            spread = spread0 + (spread1 - spread0) * t / 256;
        int sway = (noise(i, depth * 37 + x16 / 16, 9, 1, 71) - 128) / 16;
        int nx = px + drift + sway,
            ny = py + 16 * dir;
        stem_line(px, py, nx, ny, sc);
        px = nx;
        py = ny;
        /* leaves along the stem, thinning towards the tip */
        int want = dens * (256 - t / 2) / 256;
        while (want > 0) {
            if (rndi(r, 256) < (want > 256 ? 256 : want)) {
                int ox = rndr(r, -spread, spread),
                    oy = rndr(r, -spread / 2 - 8, spread / 2 + 8);
                int front = rndi(r, 2);
                int lx = rndr(r, 18, 34),
                    ly = rndr(r, 13, 22),
                    la = rndi(r, 16),
                    lt = front ? rndr(r, 90, 220) : rndr(r, 40, 120);
                int ks = ivy_s((px + ox) / 16);                              /* nearer the viewer, bigger */
                leaf_add(px + ox * ks / 256, py + oy * ks / 256, lx * ks / 256, ly * ks / 256, la, lt, front ? 2 : 1);
            }
            want -= 256;
        }
        /* a branch now and then */
        if (depth < 2 && i > 4 && rndi(r, 96) == 0)
        {
            int branch_len = len / 3 + rndi(r, len / 3 + 1),
                branch_sign = rndi(r, 2) ? 1 : -1,
                branch_drift = branch_sign * rndr(r, 3, 8);
            grow(side, r, px, py, dir, branch_len, branch_drift, spread0 / 2 + 16, 16, dens * 3 / 4, depth + 1, sc);
        }
        if (px / 16 < -6 || px / 16 > cw + 6) break;
    }
}

/* Grows the ivy's stems and leaves over the strip. */
static void grow_ivy(int side)
{
    Rgb sc = C_stem,
        sc2 = mix(C_stem, C_gap, 128);
    nleaves = 0;
    /* 1. the mass at the edge: the picture's ivy carried on, as deep as it is on each row */
    for (int y = -2; y < PH; y += 2)
        for (int X = 1; X <= 40 && X <= cw + 3; X += 2) {
            int dn = edge_dens(side, X, y);
            Rng r = rng_at(side * 7 + 1, X, y);
            if (dn <= 0 || rndi(&r, 256) >= dn) continue;
            int front = rndi(&r, 2),
                et = edge_tone[side][clampi(y, 0, PH - 1)];
            if (et < 0) et = 120;
            int lx = X * 16 + rndr(&r, -16, 16),
                ly = y * 16 + rndr(&r, -16, 16),
                rx = rndr(&r, 18, 34),
                ry = rndr(&r, 13, 22);
            int la = rndi(&r, 16),
                lt = front ? et + rndr(&r, -10, 90) : et - rndr(&r, 30, 100),
                ks = ivy_s(X);
            leaf_add(lx, ly, rx * ks / 256, ry * ks / 256, la, lt, front ? 2 : 1);
        }
    /* 2. hanging from the top of the side wall: cascades (several stems side by side, the middle ones longest), laid
       out along the wall (every 22 back-wall columns, so further apart and wider towards the viewer), short ones along
       the whole wall top, long ones near the corner and here and there further out */
    for (int slot = -1; ; slot++) {
        Rng r = rng_at(side * 7 + 2, slot, 0);
        int X = X_of_U(side, WU16[1] + (slot * 22 + rndi(&r, 10)) * 16),
            ks, near;
        if (slot < 0) X = -8 + rndi(&r, 6);
        if (X > cw + 22) break;
        ks = ivy_s(X);
        near = X < 48 ? 256 - X * 4 : 70;
        int W = rndr(&r, 8, 22) * ks / 256,
            L = 8 + rndi(&r, 22),
            n = W / 4 + 1;
        if (rndi(&r, 256) < near) L += 40 + rndi(&r, 100);
        if (X < 30) L += 50;
        L = L * ks / 256;
        for (int j = 0; j < n; j++) {
            /* 0 middle .. 256 sides */
            int off = 2 * j - (n - 1),
                m = n > 1 ? (off < 0 ? -off : off) * 256 / n : 0;
            int len = L * (256 - m * 5 / 8) / 256 * rndr(&r, 180, 256) / 256;
            int sx = (X + j * 4) * 16 + rndr(&r, -24, 24),
                dr = rndr(&r, -3, 3);
            grow(side, &r, sx, -32, 1, len, dr, 44, 28, 300, 0, sc);
        }
    }
    /* 3. climbing: from the wall's foot up the wall */
    for (int k = 0; k < 3 + cw / 60; k++) {
        Rng r = rng_at(side * 7 + 3, k, 0);
        int X = k < 2 ? 3 + k * 10 + rndi(&r, 6) : 30 + rndi(&r, cw);
        int y = foot_y(side, X) - 2;
        if (k >= 3 && rndi(&r, 2)) continue;
        int cl = 30 + rndi(&r, 70),
            dr = rndr(&r, -4, 4);
        grow(side, &r, X * 16, y * 16, -1, cl, dr, 24, 40, 260, 1, sc2);
    }
    /* draw: shadow on the wall under the leaves, then back leaves, then front leaves */
    memset(occ, 0, (size_t)cw * CVH);
    for (int i = 0; i < nleaves; i++) leaf_draw(&leaves[i], 0);
    for (int y = CVH - 1; y >= 0; y--)
        for (int X = cw; X >= 1; X--) {
            int sx = X - 1,
                sy = y - 2,
                o = sx >= 1 && sy >= 0 && occ[(size_t)sy * cw + sx - 1];
            if (o && !occ[(size_t)y * cw + X - 1]) {
                Rgb *p = px_at(X, y);
                *p = scale(*p, 208);
            }
        }
    for (int i = 0; i < nleaves; i++)
        if (leaves[i].layer == 1) {
            Leaf g = leaves[i];
            g.rx += 6;
            g.ry += 6;
            g.tone = 0;
            leaf_draw(&g, 1);
        }
    for (int i = 0; i < nleaves; i++) if (leaves[i].layer == 1) leaf_draw(&leaves[i], 1);
    for (int i = 0; i < nleaves; i++)
        if (leaves[i].layer == 2) {
            Leaf g = leaves[i];
            g.x16 += 12;
            g.y16 += 16;
            g.tone = 10;
            leaf_draw(&g, 1);
        }
    for (int i = 0; i < nleaves; i++) if (leaves[i].layer == 2) leaf_draw(&leaves[i], 1);
}

/* nearest colour among those the picture uses (its CLUT), cached per 15-bit colour */
static u16 pal[256];
static int npal;
static u16 (*qcache);
static u8 (*qhave);
static u8 (*pal_make__seen);
/* Collects the picture's own colours, so the strips use no others. */
static void pal_make(void)
{
    u8 (*const seen) = pal_make__seen;
    memset(seen, 0, (sizeof *seen * (32768)));
    memset(qhave, 0, (sizeof *qhave * (32768)));
    npal = 0;
    for (int y = 0; y < PH; y++)
        for (int x = 0; x < PW; x++) {
            u16 c = pic[y][x] & 0x7FFF;
            if (!seen[c] && npal < 256 && c) {
                seen[c] = 1;
                pal[npal++] = pic[y][x];
            }
        }
}
/* Finds the picture colour nearest to c. */
static u16 quant(Rgb c)
{
    /* rounded */
    int r = clampi(c.r + 4, 0, 255) >> 3,
        g = clampi(c.g + 4, 0, 255) >> 3,
        b = clampi(c.b + 4, 0, 255) >> 3,
        k = r | g << 5 | b << 10;
    if (!qhave[k]) {
        int best_d = 1 << 30,
            best = 0;
        for (int i = 0; i < npal; i++) {
            int dr = r5(pal[i]) - r,
                dg = g5(pal[i]) - g,
                db = b5(pal[i]) - b,
                d = 3 * dr * dr + 4 * dg * dg + 2 * db * db;
            if (d < best_d) {
                best_d = d;
                best = i;
            }
        }
        qcache[k] = npal ? pal[best] : (u16)k;
        qhave[k] = 1;
    }
    return qcache[k];
}

/* the strip's region at (X, y): green = ivy, below the side wall's foot = floor, above it = wall (the same split as
   pic_lum's, so like is compared with like) */
static int region(int side, int X, int y, Rgb c)
{
    int f16 = foot_y16(side, X);
    if (c.g >= c.r + 8 && c.g >= c.b + 8) return REG_IVY;
    if (y * 16 + 8 >= f16 + 32) return REG_FLOOR;
    if (y >= 4 && y * 16 + 8 < f16 - 48) return REG_WALL;
    return y * 16 + 8 >= f16 ? REG_FLOOR : REG_WALL;
}
/* match the strip's brightness and contrast to the room's: per region, the luminance of the strip's 10 columns next to
   the join (4-13) mapped (L' = m + (L - ms) k, k = dev / devs) onto the mean and spread of the picture's 40 columns
   next to the edge (pic_lum / pic_dev), each pixel's colour scaled by L' / L; the whole strip takes the same map, so
   its own falloff towards the viewer stays (gentle: wall_light, draw_floor) */
static void balance(int side)
{
    int sum[3] = { 0, 0, 0 },
        n[3] = { 0, 0, 0 },
        ms[3], k[3];
    long long sq[3] = { 0, 0, 0 };
    for (int X = 4; X <= 13 && X <= cw; X++)                              /* past the 3 columns blended with the edge */
        for (int y = 0; y < PH; y++) {
            Rgb c = cv[(size_t)y * cw + X - 1];
            int f16 = foot_y16(side, X),
                r = region(side, X, y, c),
                l = lum(c);
            if (r == REG_IVY || y * 16 + 8 >= f16 + 32 || (y >= 4 && y * 16 + 8 < f16 - 48)) {
                sum[r] += l;
                sq[r] += l * l;
                n[r]++;
            }
        }
    for (int r = 0; r < 3; r++) {
        /* x 16 */
        int dev = n[r] ? isqrt_i((int)((sq[r] * 256 - (long long)sum[r] * sum[r] * 256 / n[r]) / n[r])) : 0;
        ms[r] = n[r] ? sum[r] * 16 / n[r] : 0;
        k[r] = dev && pic_dev[side][r] ? clampi(pic_dev[side][r] * 256 / dev, 192, 512) : 256;
        if (!n[r] || !pic_lum[side][r]) {
            ms[r] = 0;
            k[r] = 256;
        }
    }
    ms[REG_FLOOR] = 0;                                  /* (the quilted floor has the picture's light: sr_floor) */
    for (int y = 0; y < CVH; y++)
        for (int X = 1; X <= cw; X++) {
            Rgb *p = &cv[(size_t)y * cw + X - 1];
            int r = region(side, X, y, *p),
                l = lum(*p),
                l2;
            if (!ms[r]) continue;
            l2 = clampi((pic_lum[side][r] + (l * 16 - ms[r]) * k[r] / 256) / 16, 2, 255);   /* L' */
            *p = l ? scale(*p, clampi(l2 * 256 / l, 0, 1024)) : (Rgb){ l2, l2, l2 };
        }
#ifdef WS_BACKDROP_MAIN
    if (getenv("WSB_INFO"))
        for (int r = 0; r < 3; r++)
            fprintf(stderr, "side %d region %d: picture mean %d dev %d, strip mean %d -> contrast x%d/256\n", side, r,
                    pic_lum[side][r] / 16, pic_dev[side][r] / 16, ms[r] / 16, k[r]);
#endif
}

static void sr_floor(void);
static void sr_floor_free(void);
static void sr_under(int side, int pad);
static void sr_zrows(int pad);                           /* (ws_backdrop_rooms2.inc) */
static u16 *hl_xs;                                       /* (the rows kept for --zoom-out: defined with the hall's) */
static int hl_xs_pad;
/* Redraws the side strips of the Small Strange Room (wall, floor and ivy) in perspective. */
static void build_redraw(int pad)
{
    if (!ws_need_build_redraw()) return;
    analyse();
    pal_make();
    cw = pad;
    cv = calloc((size_t)pad * CVH, sizeof *cv);
    occ = calloc((size_t)pad * CVH, 1);
    S256 = calloc((size_t)pad + 2, sizeof *S256);
    WU16 = calloc((size_t)pad + 2, sizeof *WU16);
    if (!cv || !occ || !S256 || !WU16 || !R_wall.ok || !R_floor.ok || !R_ivy.ok) {
        free(cv);
        free(occ);
        free(S256);
        free(WU16);
        cv = 0;
        occ = 0;
        S256 = WU16 = 0;
        return;
    }
    sr_floor();                                         /* (the picture's own floor, past its edges and its last row) */
    for (int side = 0; side < 2; side++) {
        persp_cols(side);
        cur_side = side;
        draw_wall(side);
        draw_floor(side);
#ifdef WS_BACKDROP_MAIN
        if (!getenv("WSB_NOIVY"))
#endif
        grow_ivy(side);
        balance(side);
        for (int y = 0; y < PH; y++)
            for (int X = 1; X <= pad; X++) {
                Rgb c = cv[(size_t)y * pad + X - 1];
                if (X <= 3) c = mix(rgb15(picx(side, 0, y)), c, X == 1 ? 110 : X == 2 ? 180 : 230);   /* the join */
                strip[(size_t)y * 2 * pad + (side ? pad + (X - 1) : pad - X)] = quant(c);
            }
        if (hl_xs && hl_xs_pad == pad) sr_under(side, pad);
    }
    if (hl_xs && hl_xs_pad == pad) sr_zrows(pad);       /* (the rows over the frame) */
    sr_floor_free();
    free(cv);
    free(occ);
    free(S256);
    free(WU16);
    cv = 0;
    occ = 0;
    S256 = WU16 = 0;
    free(leaves);
    leaves = 0;
    nleaves = capleaves = 0;
}

/* --- the rooms (docs/PORT.md "Room picture strips").  Every one is a fixed-camera room whose background is one
   pre-rendered 320 x 224 8 bpp picture with CLUT (128, 511): its left 256 columns are page (128, 0) rows 0-223, drawn
   as one sprite at frame (0, 16) (256 x 224, or 256 x 256 clipped by the frame); the right 64 columns come from page
   (256, 0) or are pieced together from 64 x 32 leftovers (the Iron Castle hall, AREA17 s3 / s4, draws its left part
   256 x 256 and its right one from page (256, 0); gen_hl takes its 224 rows like the others'), and some rooms draw
   parts of the scene as further unscaled quads over it (the roof and tree tops of AREA05, the hut and the front
   blossoms of the Dwarf Village).  The table holds where those pieces are (coordinates only); grab() puts the room's
   picture together from VRAM with them, so the redraw samples what the player sees.  area / sec name the room (the
   debug select's numbers; --ws-backdrop-rooms takes them); AREA19 s1 runs as area 2 s1, so garea / gsec / is() tell
   the game's numbers and which picture it is.  approved: on by default (the user approved that room's strips); the
   others only with --ws-backdrop on or --ws-backdrop-rooms. */
/* 8 bpp page (tx, 0): w x h texels from (u, v) to picture (x, y) */
typedef struct { short tx, u, v, w, h, x, y; } Piece;
typedef struct {
    short area, sec, h, approved;
    Piece right[6];                                      /* the right 64 columns */
    Piece over[6];                                       /* quads over the picture (texel 0 clear) */
    void (*gen)(int pad);
    short garea, gsec;                                   /* the game's area / section there, when not area / sec */
    int (*is)(void);                                     /* rooms that share them: is the grabbed picture this one's? */
} Room;
static const Room *room;                                 /* the room being drawn */
static u16 tex8(const u16 *vram, int tx, int u, int v, int cx, int cy);
static void build_redraw(int pad);
static void gen_cb(int pad);
#include "ws_backdrop_rooms.inc"
#include "ws_backdrop_rooms2.inc"
#include "ws_backdrop_kitchen.inc"
#include "ws_backdrop_engine.inc"
#include "ws_backdrop_belltower.inc"
#include "ws_backdrop_gears.inc"
#include "ws_backdrop_mermaid.inc"
#include "ws_backdrop_ironmain.inc"
#include "ws_backdrop_clock.inc"
#include "ws_backdrop_pier.inc"
#include "ws_backdrop_lake.inc"
#include "ws_backdrop_factory.inc"
#include "ws_backdrop_castle.inc"
#include "ws_backdrop_island.inc"
#include "ws_backdrop_prison.inc"
/* The tables each entry point asks for (ws_heap.h: WS_ROOM ones stay until the room changes, WS_GEN ones go when
   the call that made them returns).  Generated from the call graph and checked by tools/ws_heap_check.py: a
   function that starts using a heap table needs it in the list of every entry point that reaches it. */
static int ws_need_grab(void)
{
    static const WsTab t[] = { WS_T(pic, PH), WS_T(pic_ov, PH) };
    return ws_need(WS_ROOM, t, WS_NT(t));
}
/* Makes room for the tables that pr_take() uses. Returns 0 if there is no memory. */
static int ws_need_pr_take(void)
{
    static const WsTab t[] = { WS_T(pr_W, PH), WS_T(pr_ray, PH) };
    return ws_need(WS_ROOM, t, WS_NT(t));
}
/* Makes room for the tables that en_take() uses. Returns 0 if there is no memory. */
static int ws_need_en_take(void)
{
    static const WsTab t[] = { WS_T(en_bk, PH), WS_T(pic, PH), WS_T(pic_ov, PH) };
    return ws_need(WS_ROOM, t, WS_NT(t));
}
/* Makes room for the tables that tw_take() uses. Returns 0 if there is no memory. */
static int ws_need_tw_take(void)
{
    static const WsTab t[] = { WS_T(tw_pic, TW_H) };
    return ws_need(WS_ROOM, t, WS_NT(t));
}
/* Makes room for the tables that mm_take() uses. Returns 0 if there is no memory. */
static int ws_need_mm_take(void)
{
    static const WsTab t[] = { WS_T(mm_src, MM_NPH) };
    return ws_need(WS_ROOM, t, WS_NT(t));
}
/* Makes room for the tables that im_take() uses. Returns 0 if there is no memory. */
static int ws_need_im_take(void)
{
    static const WsTab t[] = { WS_T(im_src, PH) };
    return ws_need(WS_ROOM, t, WS_NT(t));
}
/* Makes room for the tables that ic_take() uses. Returns 0 if there is no memory. */
static int ws_need_ic_take(void)
{
    static const WsTab t[] = { WS_T(ic_l, IC_H), WS_T(ic_p, IC_H), WS_T(ic_k, IC_H), WS_T(ic_grow, IC_H),
        WS_T(ic_sky, IC_H), WS_T(ic_measure__tmp, 256), WS_T(ic_measure__sum, 256), WS_T(ic_cr, 256),
        WS_T(ic_measure__ok, IC_H), WS_T(ic_measure__srt, PW), WS_T(ic_measure__cnt, 256) };
    return ws_need(WS_ROOM, t, WS_NT(t));
}
/* Makes room for the tables that ck_take() uses. Returns 0 if there is no memory. */
static int ws_need_ck_take(void)
{
    static const WsTab t[] = { WS_T(ck_src, CK_H) };
    return ws_need(WS_ROOM, t, WS_NT(t));
}
/* Makes room for the tables that lk_build() uses. Returns 0 if there is no memory. */
static int ws_need_lk_build(void)
{
    static const WsTab t[] = { WS_T(mb_ii, 4), WS_T(mm_src, MM_NPH), WS_T(mb_band__dt, PH), WS_T(mq_l, PH),
        WS_T(mq_s, PH), WS_T(mb_band__sh, PH), WS_T(mq_bad, PH + 1), WS_T(mq_quilt__errs, PH * MQ_SW),
        WS_T(mb_band__shk, PH), WS_T(mq_k, PH), WS_T(mm_qc, 32768), WS_T(mq_quilt__ov, MQ_MB * MQ_MB),
        WS_T(mm_qh, 32768), WS_T(mq_quilt__pe, PH), WS_T(mq_quilt__ev, MQ_MB), WS_T(mq_quilt__e, MQ_MB),
        WS_T(mq_cut__E, MQ_MB), WS_T(mq_bp, MQ_NB), WS_T(mb_band__tn, PH), WS_T(mb_band__jc, PH),
        WS_T(mb_band__tf, PH), WS_T(mq_quilt__picks, 512), WS_T(mq_by, MQ_NB), WS_T(mq_bx, MQ_NB) };
    return ws_need(WS_ROOM, t, WS_NT(t));
}
/* Makes room for the tables that is_build() uses. Returns 0 if there is no memory. */
static int ws_need_is_build(void)
{
    static const WsTab t[] = { WS_T(mb_ii, 4), WS_T(mm_src, MM_NPH), WS_T(mb_band__dt, PH), WS_T(mq_l, PH),
        WS_T(mq_s, PH), WS_T(mb_band__sh, PH), WS_T(mq_bad, PH + 1), WS_T(mq_quilt__errs, PH * MQ_SW),
        WS_T(mb_band__shk, PH), WS_T(mq_k, PH), WS_T(mm_qc, 32768), WS_T(mq_quilt__ov, MQ_MB * MQ_MB),
        WS_T(mm_qh, 32768), WS_T(mq_quilt__pe, PH), WS_T(mq_quilt__ev, MQ_MB), WS_T(mq_quilt__e, MQ_MB),
        WS_T(mq_cut__E, MQ_MB), WS_T(mq_bp, MQ_NB), WS_T(mb_band__tn, PH), WS_T(mb_band__jc, PH),
        WS_T(mb_band__tf, PH), WS_T(mq_quilt__picks, 512), WS_T(mq_by, MQ_NB), WS_T(mq_bx, MQ_NB) };
    return ws_need(WS_ROOM, t, WS_NT(t));
}
/* Makes room for the tables that is_build_up() uses. Returns 0 if there is no memory. */
static int ws_need_is_build_up(void)
{
    static const WsTab t[] = { WS_T(mb_ii, 4), WS_T(mm_src, MM_NPH), WS_T(mb_band__dt, PH), WS_T(mq_l, PH),
        WS_T(mq_s, PH), WS_T(mb_band__sh, PH), WS_T(mq_bad, PH + 1), WS_T(mq_quilt__errs, PH * MQ_SW),
        WS_T(mb_band__shk, PH), WS_T(mq_k, PH), WS_T(mm_qc, 32768), WS_T(mq_quilt__ov, MQ_MB * MQ_MB),
        WS_T(mm_qh, 32768), WS_T(mq_quilt__pe, PH), WS_T(mq_quilt__ev, MQ_MB), WS_T(mq_quilt__e, MQ_MB),
        WS_T(mq_cut__E, MQ_MB), WS_T(mq_bp, MQ_NB), WS_T(mb_band__tn, PH), WS_T(mb_band__jc, PH),
        WS_T(mb_band__tf, PH), WS_T(mq_quilt__picks, 512), WS_T(mq_by, MQ_NB), WS_T(mq_bx, MQ_NB) };
    return ws_need(WS_ROOM, t, WS_NT(t));
}
/* Makes room for the tables that main() uses. Returns 0 if there is no memory. */
static int ws_need_main(void)
{
    static const WsTab t[] = { WS_T(tw_pic, TW_H), WS_T(im_src, PH), WS_T(pic, PH), WS_T(en_bk, PH),
        WS_T(pic_ov, PH) };
    return ws_need(WS_ROOM, t, WS_NT(t));
}
/* Makes room for the tables that tw_main() uses. Returns 0 if there is no memory. */
static int ws_need_tw_main(void)
{
    static const WsTab t[] = { WS_T(tw_pic, TW_H) };
    return ws_need(WS_ROOM, t, WS_NT(t));
}
/* Makes room for the tables that im_main() uses. Returns 0 if there is no memory. */
static int ws_need_im_main(void)
{
    static const WsTab t[] = { WS_T(im_src, PH) };
    return ws_need(WS_ROOM, t, WS_NT(t));
}
/* Makes room for the tables that tw_build() uses. Returns 0 if there is no memory. */
static int ws_need_tw_build(void)
{
    static const WsTab t[] = { WS_T(tw_analyse__cnt, 5), WS_T(tw_rgb, TW_H), WS_T(tw_analyse__sl, TW_H + 1),
        WS_T(tw_analyse__sn, TW_H + 1), WS_T(tw_bad, TW_H + 1), WS_T(tw_pic, TW_H), WS_T(tw_gs, TW_H),
        WS_T(tw_lab, TW_H), WS_T(tw_quilt__cand, PW * 64), WS_T(tw_quilt__errs, PW * 64), WS_T(qcache, 32768),
        WS_T(tw_quilt__ctx, VB_MAXH), WS_T(tw_join__d, TW_H), WS_T(qhave, 32768), WS_T(tw_pal__seen, 32768),
        WS_T(tw_quilt__em, VB_MAXH), WS_T(tw_quilt__ev, VB_MAXH), WS_T(vb_E, VB_MAXH), WS_T(tw_quilt__tg, VB_MAXH),
        WS_T(tw_soft__d, TW_H), WS_T(tw_quilt__hv, VB_MAXH), WS_T(tw_quilt__tl, VB_MAXH), WS_T(tw_contrast__ms, TW_H),
        WS_T(tw_contrast__k256, TW_H), WS_T(tw_contrast__mp, TW_H), WS_T(tw_slices__cs, PW), WS_T(tw_slices__ce, PW),
        WS_T(tw_ol, TW_OLW) };
    return ws_need(WS_GEN, t, WS_NT(t));
}
/* Makes room for the tables that mm_build() uses. Returns 0 if there is no memory. */
static int ws_need_mm_build(void)
{
    static const WsTab t[] = { WS_T(mb_ii, 4), WS_T(mm_src, MM_NPH), WS_T(mb_band__dt, PH), WS_T(mq_l, PH),
        WS_T(mq_s, PH), WS_T(mb_band__sh, PH), WS_T(mq_bad, PH + 1), WS_T(mq_quilt__errs, PH * MQ_SW),
        WS_T(mp_al, PH), WS_T(mp_a, PH), WS_T(mp_l, PH), WS_T(mp_gen__map, PH * MP_TW), WS_T(mb_band__shk, PH),
        WS_T(mq_k, PH), WS_T(mm_qc, 32768), WS_T(mq_quilt__ov, MQ_MB * MQ_MB), WS_T(mm2_gen__map, PH * M2_TW),
        WS_T(mp_ab, PH * MP_TW), WS_T(mp_fbk, PH * MP_TW), WS_T(mp_lb, PH * MP_TW), WS_T(mm_qh, 32768),
        WS_T(m2_fb, PH * M2_TW), WS_T(m2_mb, PH * M2_TW), WS_T(mp_f, MP_FH), WS_T(mq_quilt__pe, PH),
        WS_T(mp_n, MP_NH), WS_T(mq_quilt__ev, MQ_MB), WS_T(mq_quilt__e, MQ_MB), WS_T(mq_cut__E, MQ_MB),
        WS_T(mp_fd, MQ_NB), WS_T(m2_mt, MQ_NB), WS_T(m2_ft, MQ_NB), WS_T(mp_at, MQ_NB), WS_T(mq_bp, MQ_NB),
        WS_T(mp_fu, MQ_NB), WS_T(mb_band__tn, PH), WS_T(mp_ac, PH), WS_T(mp_lc, PH), WS_T(mb_band__jc, PH),
        WS_T(mb_band__tf, PH), WS_T(mm1_gen__sand, PH), WS_T(mq_quilt__picks, 512), WS_T(mq_by, MQ_NB),
        WS_T(mp_lt, MQ_NB), WS_T(mq_bx, MQ_NB) };
    return ws_need(WS_GEN, t, WS_NT(t));
}
/* Makes room for the tables that im_gen() uses. Returns 0 if there is no memory. */
static int ws_need_im_gen(void)
{
    static const WsTab t[] = { WS_T(im_src, PH), WS_T(im_qc, 32768), WS_T(im_qh, 32768) };
    return ws_need(WS_GEN, t, WS_NT(t));
}
/* Makes room for the tables that ic_gen() uses. Returns 0 if there is no memory. */
static int ws_need_ic_gen(void)
{
    static const WsTab t[] = { WS_T(ic_l, IC_H), WS_T(ic_p, IC_H), WS_T(ic_k, IC_H), WS_T(ic_grow, IC_H),
        WS_T(ic_sky, IC_H), WS_T(ic_cr, 256) };
    return ws_need(WS_GEN, t, WS_NT(t));
}
/* Makes room for the tables that ck_gen() uses. Returns 0 if there is no memory. */
static int ws_need_ck_gen(void)
{
    static const WsTab t[] = { WS_T(ck_src, CK_H), WS_T(ck_qc, 32768), WS_T(ck_qh, 32768), WS_T(ck_gu.g, 58 * 62),
        WS_T(ck_gw.g, 58 * 62), WS_T(ck_profile__acc, CK_PB), WS_T(ck_profile__raw, CK_PB), WS_T(ck_pr, CK_PB),
        WS_T(ck_gen__ds, CK_H), WS_T(ck_gen__dl, CK_H), WS_T(ck_pl, CK_PB), WS_T(ck_gen__lok, CK_H),
        WS_T(ck_gen__ln, CK_H) };
    return ws_need(WS_GEN, t, WS_NT(t));
}
/* Makes room for the tables that build_redraw() uses. Returns 0 if there is no memory. */
static int ws_need_build_redraw(void)
{
    static const WsTab t[] = { WS_T(samp, PW * PH), WS_T(pic, PH), WS_T(qcache, 32768), WS_T(pal_make__seen, 32768),
        WS_T(qhave, 32768), WS_T(edge_depth, 2), WS_T(floor_tone, 2), WS_T(edge_tone, 2), WS_T(edge_ivy, 2) };
    return ws_need(WS_GEN, t, WS_NT(t));
}
/* Makes room for the tables that build_mirror() uses. Returns 0 if there is no memory. */
static int ws_need_build_mirror(void)
{
    static const WsTab t[] = { WS_T(pic, PH) };
    return ws_need(WS_GEN, t, WS_NT(t));
}
/* Makes room for the tables that gen_a5() uses. Returns 0 if there is no memory. */
static int ws_need_gen_a5(void)
{
    static const WsTab t[] = { WS_T(samp, PW * PH), WS_T(A5_rrow, 2), WS_T(pic, PH), WS_T(qcache, 32768),
        WS_T(pal_make__seen, 32768), WS_T(qhave, 32768), WS_T(a5_stones__stk, 77 * A5_SW * 2),
        WS_T(balance_regions__hp, NREG), WS_T(balance_regions__hs, NREG), WS_T(a5_stones__m, 2), WS_T(A5_stc, 256),
        WS_T(A5_sta, 257) };
    return ws_need(WS_GEN, t, WS_NT(t));
}
/* Makes room for the tables that gen_bt() uses. Returns 0 if there is no memory. */
static int ws_need_gen_bt(void)
{
    static const WsTab t[] = { WS_T(bt_stone__sa, PH + 1), WS_T(bt_stone__si, PH + 1), WS_T(bt_stone__sl, PH + 1),
        WS_T(bt_sa, PH), WS_T(bt_sr, PH), WS_T(pic, PH), WS_T(bt_stone__st, PH), WS_T(bt_m, PH), WS_T(bt_mask__o, PH),
        WS_T(qcache, 32768), WS_T(pal_make__seen, 32768), WS_T(qhave, 32768), WS_T(bt_fc, 2), WS_T(bt_gn, 2),
        WS_T(bt_dl, 2), WS_T(bt_rd, 2), WS_T(bt_tone, 2), WS_T(bt_mu, 2), WS_T(bt_gp, 2) };
    return ws_need(WS_GEN, t, WS_NT(t));
}
/* Makes room for the tables that gen_cb() uses. Returns 0 if there is no memory. */
static int ws_need_gen_cb(void)
{
    static const WsTab t[] = { WS_T(vb_quilt__err, 320 * 128), WS_T(pic, PH), WS_T(qcache, 32768),
        WS_T(vb_quilt__win, VB_MAXH), WS_T(vb_period__L, PH), WS_T(pal_make__seen, 32768), WS_T(qhave, 32768),
        WS_T(vb_quilt__em, VB_MAXH), WS_T(vb_quilt__ev, VB_MAXH), WS_T(vb_E, VB_MAXH), WS_T(cb_tone__d, PH),
        WS_T(cb_ftone__d, PH), WS_T(vb_quilt__pm, VB_MAXH) };
    return ws_need(WS_GEN, t, WS_NT(t));
}
/* Makes room for the tables that gen_cv() uses. Returns 0 if there is no memory. */
static int ws_need_gen_cv(void)
{
    static const WsTab t[] = { WS_T(vb_quilt__err, 320 * 128), WS_T(pic, PH), WS_T(qcache, 32768),
        WS_T(vb_quilt__win, VB_MAXH), WS_T(vb_period__L, PH), WS_T(pal_make__seen, 32768), WS_T(qhave, 32768),
        WS_T(vb_quilt__em, VB_MAXH), WS_T(vb_quilt__ev, VB_MAXH), WS_T(vb_E, VB_MAXH), WS_T(cv_tone__jd, PH),
        WS_T(vb_quilt__pm, VB_MAXH),
        WS_T(rq_quilt__cand, (PW / 2 + 1) * (PH / 2 + 1)), WS_T(rq_quilt__errs, (PW / 2 + 1) * (PH / 2 + 1)),
        WS_T(rq_quilt__ev, VB_MAXH), WS_T(rq_quilt__em, VB_MAXH) };
    return ws_need(WS_GEN, t, WS_NT(t));
}
/* Makes room for the tables that gen_en() uses. Returns 0 if there is no memory. */
static int ws_need_gen_en(void)
{
    static const WsTab t[] = { WS_T(pic, PH), WS_T(en_bk, PH), WS_T(pic_ov, PH), WS_T(en_tp, 3), WS_T(qcache, 32768),
        WS_T(pal_make__seen, 32768), WS_T(qhave, 32768), WS_T(en_vp, 3) };
    return ws_need(WS_GEN, t, WS_NT(t));
}
/* Makes room for the tables that gen_gr() uses. Returns 0 if there is no memory. */
static int ws_need_gen_gr(void)
{
    static const WsTab t[] = { WS_T(gr_raw, PH), WS_T(gr_alb, PH), WS_T(gr_light__C, PH + 1),
        WS_T(gr_light__S, PH + 1), WS_T(gr_lf, PH), WS_T(pic, PH), WS_T(pic_ov, PH), WS_T(gr_flat, PH),
        WS_T(qcache, 32768), WS_T(pal_make__seen, 32768), WS_T(qhave, 32768), WS_T(gr_bm, GR_NC), WS_T(gr_fd, GR_NF),
        WS_T(gr_bd, GR_NC) };
    return ws_need(WS_GEN, t, WS_NT(t));
}
/* Makes room for the tables that gen_hl() uses. Returns 0 if there is no memory. */
static int ws_need_gen_hl(void)
{
    static const WsTab t[] = { WS_T(hl_gsrc, PH), WS_T(hl_dn, PH), WS_T(hl_rho, 3), WS_T(hl_la, HL_NJ), WS_T(hl_tb, HL_NJ),
        WS_T(hl_ta, HL_NJ), WS_T(vb_quilt__err, 320 * 128), WS_T(hl_raw, PH), WS_T(hl_p0, PH), WS_T(pic, PH),
        WS_T(hl_m, PH), WS_T(qcache, 32768), WS_T(vb_quilt__win, VB_MAXH), WS_T(vb_period__L, PH),
        WS_T(pal_make__seen, 32768), WS_T(qhave, 32768), WS_T(vb_quilt__ev, VB_MAXH), WS_T(vb_E, VB_MAXH),
        WS_T(vb_quilt__em, VB_MAXH), WS_T(hl_vb, HL_NJ), WS_T(hl_ms, HL_NJ), WS_T(hl_md, HL_NJ),
        WS_T(vb_quilt__pm, VB_MAXH), WS_T(hl_light__tmp, 6), WS_T(hl_ea, PH), WS_T(hl_eb, PH), WS_T(hl_lvl, HL_NJ),
        WS_T(hl_light__qs, HL_NJ), WS_T(hl_light__fa, HL_NJ), WS_T(hl_light__q, HL_NJ), WS_T(hl_light__fb, HL_NJ) };
    return ws_need(WS_GEN, t, WS_NT(t));
}
/* Makes room for the tables that gen_kt() uses. Returns 0 if there is no memory. */
static int ws_need_gen_kt(void)
{
    static const WsTab t[] = { WS_T(pic, PH), WS_T(qcache, 32768), WS_T(pal_make__seen, 32768), WS_T(qhave, 32768),
        WS_T(kt_prof, 2), WS_T(kt_pl, 2), WS_T(kt_fl, 2), WS_T(kt_pr, 2), WS_T(kt_pan, PH),
        WS_T(kt_analyse__raw, PH) };
    return ws_need(WS_GEN, t, WS_NT(t));
}
/* Makes room for the tables that gen_lf() uses. Returns 0 if there is no memory. */
static int ws_need_gen_lf(void)
{
    static const WsTab t[] = { WS_T(pic, PH), WS_T(lf_fm, LF_D), WS_T(lf_sources__srt, LF_NS), WS_T(lf_sl, LF_NS),
        WS_T(lf_ramp, 256), WS_T(lf_sources__sum, 256), WS_T(lf_dt, PH), WS_T(lf_sy, LF_NS), WS_T(lf_sx, LF_NS),
        WS_T(lf_sources__cnt, 256) };
    return ws_need(WS_GEN, t, WS_NT(t));
}
/* Makes room for the tables that gen_pr() uses. Returns 0 if there is no memory. */
static int ws_need_gen_pr(void)
{
    static const WsTab t[] = { WS_T(pr_W, PH), WS_T(pr_S, PH), WS_T(pr_D, PH), WS_T(pr_B, PH), WS_T(pr_C, PH),
        WS_T(pr_ray, PH), WS_T(pic, PH), WS_T(pr_trunk__M, PH), WS_T(pr_lab, PH), WS_T(pr_leaves__seen, PH),
        WS_T(pr_light__hist, 400), WS_T(pr_leaves__L, PR_MAXL), WS_T(pr_leaves__tmp, PR_MAXP),
        WS_T(pr_leaves__vs, PR_MAXP), WS_T(pr_leaves__us, PR_MAXP), WS_T(pr_base__d, PH),
        WS_T(pr_leaves__py, PR_MAXP), WS_T(pr_leaves__px, PR_MAXP), WS_T(pr_light__cnt, 400), WS_T(pr_light__g, 400),
        WS_T(pr_light__g2, 400),
        WS_T(vb_E, VB_MAXH),                             /* (pr_zrows' quilt) */
        WS_T(rq_quilt__cand, (PW / 2 + 1) * (PH / 2 + 1)), WS_T(rq_quilt__errs, (PW / 2 + 1) * (PH / 2 + 1)),
        WS_T(rq_quilt__ev, VB_MAXH), WS_T(rq_quilt__em, VB_MAXH) };
    return ws_need(WS_GEN, t, WS_NT(t));
}
/* Makes room for the tables that gen_rw() uses. Returns 0 if there is no memory. */
static int ws_need_gen_rw(void)
{
    static const WsTab t[] = { WS_T(rw_alb, PH), WS_T(rw_light__S, PH + 1), WS_T(rw_light__C, PH + 1),
        WS_T(rw_lf, PH), WS_T(pic, PH), WS_T(th_p0, PH), WS_T(rw_raw, PH),
        WS_T(rq_quilt__cand, (PW / 2 + 1) * (PH / 2 + 1)), WS_T(rq_quilt__errs, (PW / 2 + 1) * (PH / 2 + 1)),
        WS_T(pic_ov, PH), WS_T(qcache, 32768), WS_T(pal_make__seen, 32768), WS_T(qhave, 32768),
        WS_T(rq_quilt__ev, VB_MAXH), WS_T(rq_quilt__em, VB_MAXH), WS_T(vb_E, VB_MAXH), WS_T(rw_join__jd, PH) };
    return ws_need(WS_GEN, t, WS_NT(t));
}
/* Makes room for the tables that gen_st() uses. Returns 0 if there is no memory. */
static int ws_need_gen_st(void)
{
    static const WsTab t[] = { WS_T(st_light__C, PH + 1), WS_T(st_light__S, PH + 1), WS_T(vb_quilt__err, 320 * 128),
        WS_T(st_lf, PH), WS_T(pic, PH), WS_T(qcache, 32768), WS_T(vb_quilt__win, VB_MAXH), WS_T(vb_period__L, PH),
        WS_T(pal_make__seen, 32768), WS_T(qhave, 32768), WS_T(vb_quilt__em, VB_MAXH), WS_T(vb_quilt__ev, VB_MAXH),
        WS_T(vb_E, VB_MAXH), WS_T(st_join__jd, PH), WS_T(vb_quilt__pm, VB_MAXH),
        WS_T(rq_quilt__cand, (PW / 2 + 1) * (PH / 2 + 1)), WS_T(rq_quilt__errs, (PW / 2 + 1) * (PH / 2 + 1)),
        WS_T(rq_quilt__ev, VB_MAXH), WS_T(rq_quilt__em, VB_MAXH) };
    return ws_need(WS_GEN, t, WS_NT(t));
}
/* Makes room for the tables that gen_th() uses. Returns 0 if there is no memory. */
static int ws_need_gen_th(void)
{
    static const WsTab t[] = { WS_T(th_plaster_light__M, PH), WS_T(vb_quilt__err, 320 * 128), WS_T(th_raw, PH),
        WS_T(th_p0, PH), WS_T(pic, PH), WS_T(pic_ov, PH), WS_T(th_m, PH), WS_T(qcache, 32768),
        WS_T(vb_quilt__win, VB_MAXH), WS_T(vb_period__L, PH), WS_T(pal_make__seen, 32768), WS_T(qhave, 32768),
        WS_T(vb_quilt__ev, VB_MAXH), WS_T(vb_E, VB_MAXH), WS_T(vb_quilt__em, VB_MAXH), WS_T(th_register__P, 2),
        WS_T(th_D, 2), WS_T(th_join__jd, PH), WS_T(vb_quilt__pm, VB_MAXH), WS_T(th_dj, 2) };
    return ws_need(WS_GEN, t, WS_NT(t));
}
/* Makes room for the tables that gen_up() uses. Returns 0 if there is no memory. */
static int ws_need_gen_up(void)
{
    static const WsTab t[] = { WS_T(up_alb, PH), WS_T(up_alf, PH), WS_T(up_light__C, PH + 1),
        WS_T(up_light__S, PH + 1), WS_T(up_contrast__lm, PH), WS_T(up_lf, PH), WS_T(pic, PH),
        WS_T(rq_quilt__cand, (PW / 2 + 1) * (PH / 2 + 1)), WS_T(rq_quilt__errs, (PW / 2 + 1) * (PH / 2 + 1)),
        WS_T(qcache, 32768), WS_T(up_al1, PH), WS_T(pal_make__seen, 32768), WS_T(qhave, 32768),
        WS_T(rq_quilt__ev, VB_MAXH), WS_T(rq_quilt__em, VB_MAXH), WS_T(vb_E, VB_MAXH), WS_T(up_contrast__hp, PH),
        WS_T(up_join__jd, PH) };
    return ws_need(WS_GEN, t, WS_NT(t));
}
/* Makes room for the tables that gen_vb() uses. Returns 0 if there is no memory. */
static int ws_need_gen_vb(void)
{
    static const WsTab t[] = { WS_T(samp, PW * PH), WS_T(vb_quilt__err, 320 * 128), WS_T(pic, PH),
        WS_T(qcache, 32768), WS_T(vb_quilt__win, VB_MAXH), WS_T(vb_period__L, PH), WS_T(pal_make__seen, 32768),
        WS_T(qhave, 32768), WS_T(vb_s, 700), WS_T(vb_quilt__em, VB_MAXH), WS_T(vb_quilt__ev, VB_MAXH),
        WS_T(vb_E, VB_MAXH), WS_T(vb_quilt__pm, VB_MAXH), WS_T(VB_rf, 3), WS_T(VB_rc, 3) };
    return ws_need(WS_GEN, t, WS_NT(t));
}
#define PIECES_TOP4 { 128, 0, 224, 64, 32, 256, 0 }, { 128, 64, 224, 64, 32, 256, 32 }, { 128, 128, 224, 64, 32, 256, 64 }, \
                    { 128, 192, 224, 64, 32, 256, 96 }
#define OVER_A5 { { 256, 0, 112, 56, 104, 0, 0 }, { 256, 56, 112, 200, 104, 56, 0 }, { 256, 144, 0, 64, 80, 256, 24 }, \
                  { 256, 64, 80, 152, 32, 88, 192 } }
#define OVER_VILLAGE { { 256, 80, 96, 152, 104, 44, 44 }, { 256, 144, 48, 72, 48, 4, 137 }, { 256, 8, 200, 56, 32, 260, 116 }, \
                       { 256, 8, 8, 192, 32, 0, 192 }, { 256, 8, 48, 128, 40, 192, 184 } }
static const Room ROOMS[] = {
    { 2, 5, 224, 1, { { 256, 0, 0, 64, 224, 256, 0 } }, { { 0 } }, build_redraw },            /* Small Strange Room */
    { 5, 1, 224, 1, { PIECES_TOP4, { 256, 0, 0, 64, 96, 256, 128 } }, OVER_A5, gen_a5 },    /* the house with the wall */
    { 5, 3, 224, 1, { PIECES_TOP4, { 256, 0, 0, 64, 96, 256, 128 } }, OVER_A5, gen_a5 },
    { 19, 1, 224, 1, { PIECES_TOP4, { 256, 8, 96, 64, 96, 256, 128 } }, OVER_VILLAGE, gen_cb, 2, 1, v_cherry },   /* Dwarf
      Village in blossom: AREA19 s1 runs as area 2 s1 (GAME.area), told apart from AREA02 s1 by its picture */
    { 2, 1, 224, 1, { PIECES_TOP4, { 256, 8, 96, 64, 96, 256, 128 } }, OVER_VILLAGE, gen_vb, 0, 0, v_not_cherry },
    { 11, 2, 224, 1, { { 256, 0, 0, 64, 224, 256, 0 } }, { { 256, 64, 0, 88, 80, 24, 128 } }, gen_cv },   /* the cave with
      the brick tower (the tower's foot and door drawn again over the player) */
    { 9, 5, 224, 1, { { 256, 0, 0, 64, 224, 256, 0 } }, { { 256, 64, 0, 192, 152, 0, 80 }, { 256, 64, 144, 128, 112, 192, 8 } },
      gen_st },                                          /* the brick wall with the staircase (the stair drawn again
                                                            over the player as two quads) */
    { 9, 3, 224, 1, { { 256, 0, 0, 64, 224, 256, 0 } }, { { 256, 64, 0, 40, 136, 0, 72 }, { 256, 104, 0, 40, 136, 280, 72 } },
      gen_th },                                          /* the treasure hall (the arches drawn again over the player) */
    { 9, 4, 224, 1, { { 256, 0, 0, 64, 224, 256, 0 } }, { { 256, 64, 0, 192, 152, 0, 8 }, { 256, 64, 144, 128, 112, 192, 120 } },
      gen_rw },                                          /* the rock wall with the stair down to the right (the stair
                                                            drawn again over the player as two quads; rooms2.inc) */
    { 17, 3, 256, 1, { { 256, 0, 0, 64, 224, 256, 0 } }, { { 0 } }, gen_hl },   /* the Iron Castle hall (256 rows drawn) */
    { 17, 4, 256, 1, { { 256, 0, 0, 64, 224, 256, 0 } }, { { 0 } }, gen_hl },
    { 16, 4, TW_H, 1, { { 0 } }, { { 0 } }, gen_tw },   /* the green tower: a 672-row picture moved by the camera (its
                                                            pieces and hook: TW_P / tw_take, rooms2.inc) */
    { 18, 2, 256, 1, { { 256, 0, 0, 64, 224, 256, 0 } }, { { 0 } }, gen_kt },   /* the witch's kitchen (256 rows drawn;
                                                            ws_backdrop_kitchen.inc) */
    { 17, 5, 256, 1, { { 256, 0, 0, 64, 224, 256, 0 } }, { { 0 } }, gen_en },   /* the Iron Castle engine room (preview;
                                                            ws_backdrop_engine.inc) */
    { 16, 5, 256, 1, { { 256, 0, 0, 64, 224, 256, 0 } }, { { 256, 72, 96, 48, 80, 136, 0 }, { 256, 64, 0, 88, 96, 64, 0 },
      { 256, 152, 0, 96, 96, 152, 0 }, { 256, 136, 104, 88, 24, 0, 199 } }, gen_bt },   /* the bell tower (the clapper, the
                                                            bell and the floor's near left part drawn again over the
                                                            player; ws_backdrop_belltower.inc) */
    { 16, 3, 256, 1, { { 256, 0, 0, 64, 224, 256, 0 } }, { { 256, 64, 0, 144, 144, 0, 80 }, { 256, 64, 144, 72, 96, 244, 128 } },
      gen_gr },                                          /* the gears room (ws_backdrop_gears.inc) */
    { 16, 6, 256, 1, { { 256, 0, 0, 64, 224, 256, 0 } }, { { 256, 64, 0, 144, 144, 0, 80 }, { 256, 64, 144, 72, 96, 244, 128 },
      { 256, 184, 216, 64, 40, 252, 184 } }, gen_gr },
    { 6, 2, MM_H2, 1, { { 0 } }, { { 0 } }, gen_mm },   /* the mermaid on her rock: the sea is a loop of four pictures */
    { 6, 1, MM_H1, 1, { { 0 } }, { { 0 } }, gen_mm },   /* the Singing Rock beach: a 640-column picture moved by the
                                                            camera, its two ends (mm_take, ws_backdrop_mermaid.inc) */
    { 17, 2, IM_H, 1, { { 0 } }, { { 0 } }, gen_im },   /* the Iron Castle main room: a 640-column picture moved by the
                                                            camera, its two ends (im_take, ws_backdrop_ironmain.inc) */
    { 8, 1, 224, 1, { { 256, 0, 0, 64, 224, 256, 0 } }, { { 0 } }, gen_pr },   /* Baccus Pier: the picture over a water layer, light
                                                            rays over both (pr_take, ws_backdrop_pier.inc) */
    { 8, 3, 224, 1, { { 256, 0, 0, 64, 224, 256, 0 } }, { { 0 } }, gen_pr },
    { 11, 1, 224, 1, { { 256, 0, 0, 64, 224, 256, 0 } }, { { 256, 64, 0, 80, 181, 238, 43 } }, gen_lf },   /* the Lumberjack Factory (ws_backdrop_factory.inc) */
    { 17, 1, IC_HM, 1, { { 0 } }, { { 0 } }, gen_ic },   /* the Iron Castle's entrance: a 384-row picture drawn from frame
                                                            row -144 (ic_take, ws_backdrop_castle.inc) */
    { 9, 2, CK_HM, 1, { { 0 } }, { { 0 } }, gen_ck },   /* the grandfather clock room: a 480 x 288 picture moved by the
                                                            camera, its two ends (ck_take, ws_backdrop_clock.inc; preview) */
    { 9, 1, LK_HM, 1, { { 0 } }, { { 0 } }, gen_lk },   /* the Lake's beach: a 512-column picture moved by the camera,
                                                            its right end (lk_take, ws_backdrop_lake.inc; preview) */
    { 9, 1, IS_HM, 1, { { 0 } }, { { 0 } }, gen_is },   /* the Lake's island screen (the mansion's base): a 640-column
                                                            mosaic, its two ends (is_take, ws_backdrop_island.inc; preview) */
    { 2, 2, 224, 1, { { 256, 0, 0, 64, 224, 256, 0 } }, { { 0 } }, gen_up },   /* the Underground Prison, lit (preview;
                                                            ws_backdrop_prison.inc) */
};
#define NROOMS ((int)(sizeof ROOMS / sizeof ROOMS[0]))
const char *port_ws_backdrop_rooms;                      /* --ws-backdrop-rooms A:S,A:S,... (decimal; "all") */
#ifdef __3DS__
/* The 3DS: the green tower stays off, for the memory its generation needs (10.8 MB of tables for a moment, by far the
   most of any room: the beach / mermaid 7.6 MB, the lake 6.6 MB, the pier 5.0 MB, all on; not tried on a console).
   Its time is no longer the reason: since 2026-11-22 the strips are made once per room and width (ws_cache: in memory,
   and in ws_cache/ on the SD card, so a later visit or session takes them from there), and the slowest generators
   are 3-10 times faster (the same strips), so the rooms that were off for their time (Dwarf Village in blossom,
   the brick wall with the staircase, the cave with the brick tower, Dwarf Village, the rock wall with the stair:
   0.1-0.3 s on a PC now, i386, one core) freeze an Old 3DS (some 30-50 times slower) for some 3-13 s once, on the
   first visit ever (a New 3DS about a third of that). */
static const struct { short area, sec; } N3DS_OFF[] = {
    { 16, 4 },   /* the green tower: 0.3-0.4 s on a PC and 10.8 MB */
};
#endif
/* Tells whether the strips of a room are on, from the option that lists the rooms. */
static int room_enabled(const Room *r)
{
    const char *l = port_ws_backdrop_rooms;
#ifdef __3DS__
    for (unsigned i = 0; i < sizeof N3DS_OFF / sizeof N3DS_OFF[0]; i++)
        if (N3DS_OFF[i].area == r->area && N3DS_OFF[i].sec == r->sec) return 0;
#endif
    if (l) {
        if (!strcmp(l, "all")) return 1;
        while (*l) {
            int a, s,
                n = 0;
            if (sscanf(l, "%d:%d%n", &a, &s, &n) == 2 && a == r->area && s == r->sec) return 1;
            while (*l && *l != ',') l++;
            if (*l == ',') l++;
        }
        return 0;
    }
    return enabled == 3 || r->approved;
}

/* Creates the side strips of the current room, choosing the method that belongs to it. */
static void build(int pad)
{
    free(strip);
    strip = calloc((size_t)2 * pad * PH, 2);
    strip_pad = pad;
    if (!strip) return;
    if (enabled == 2 && room->gen == build_redraw) build_mirror(pad);
    else room->gen(pad);
}

/* the room's picture (with its pieces and quads) from VRAM: 8 bpp pages at row 0, CLUT at (cx, cy); vram is 1024 x 512
   words */
static u16 tex8(const u16 *vram, int tx, int u, int v, int cx, int cy)
{
    u16 w = vram[(size_t)(v & 511) * 1024 + ((tx + u / 2) & 1023)];
    return vram[(size_t)(cy & 511) * 1024 + ((cx + (u & 1 ? w >> 8 : w & 255)) & 1023)];
}
#ifndef WS_BACKDROP_MAIN
/* Tells whether the engine room uses the GL version of its strips. */
static int en_gl(void) { return ws_gl(); }
#else
/* Tells whether the strips being shown are the GL version (standalone tool build). */
static int en_gl(void) { return shown_gl; }
#endif
/* Copies the room's picture out of VRAM and returns its hash. */
static u32 grab(const u16 *vram, int cx, int cy)
{
    if (!ws_need_grab()) return 0;
    u32 h = 2166136261u;
    /* the left 256 columns, then the right pieces, then the quads drawn over the picture */
    for (int y = 0; y < PH; y++)
        for (int x = 0; x < 256; x++) pic[y][x] = tex8(vram, 128, x, y, cx, cy);
    for (int i = 0; i < 6; i++) {
        const Piece *p = &room->right[i];
        for (int y = 0; y < p->h; y++)
            for (int x = 0; x < p->w; x++)
                if (p->y + y < PH && p->x + x < PW)
                    pic[p->y + y][p->x + x] = tex8(vram, p->tx, p->u + x, p->v + y, cx, cy);
    }
    memset(pic_ov, 0, (sizeof *pic_ov * (PH)));
    for (int i = 0; i < 6; i++) {
        const Piece *p = &room->over[i];
        for (int y = 0; y < p->h; y++)
            for (int x = 0; x < p->w; x++) {
                u16 c = tex8(vram, p->tx, p->u + x, p->v + y, cx, cy);
                if (c && p->y + y < PH && p->x + x < PW) {
                    pic[p->y + y][p->x + x] = c;
                    pic_ov[p->y + y][p->x + x] = 1;
                }
            }
    }
    if (room->gen == gen_pr) pr_take(vram);              /* (its water and ray layers) */
    /* (its scene: 19 more quads, as the renderer shows them) */
    if (room->gen == gen_en) en_take(vram, cx, cy, en_gl());
    /* a hash of the whole picture (FNV-1a style) */
    for (int y = 0; y < PH; y++)
        for (int x = 0; x < PW; x++) h = (h ^ pic[y][x]) * 16777619u;
    return h;
}

#ifndef WS_BACKDROP_MAIN
/* sprite (cmd 0x64/0x65) at screen (x, y) of w x h texels from (u, v), page (tx, ty, depth), CLUT (cx, cy):
   the strip buffer when it is the left part of a listed room's picture (left strip at columns 0..pad-1, right strip
   at pad..2pad-1, PH rows, *rows set to PH), else 0 */
extern int port_gpu_is_gl(void);                          /* shims/gpu.c */
/* the room changed (ws_heap.c, before its WS_ROOM tables go): the strips and every cache key that depends on those
   tables, so the next room, or this one again, builds anew */
static u16 *en_zb;                                        /* (en_zoom's rows) */
static u16 *kt_zb;                                        /* (kt_zoom's) */
static unsigned char *kt_zf, *kt_zm;
static int en_zb_pad;
/* Frees every strip and forgets the current room. */
static void backdrop_reset(void)
{
    free(strip);
    strip = 0;
    strip_pad = 0;
    strip_sum = 0;
    room = 0;
    free(tw_strip);
    free(tw_xs);
    free(tw_xc);
    tw_strip = tw_xs = tw_xc = 0;
    tw_pad = 0;
    tw_sum = 0;
    free(mm_strip);
    free(mm_buf);
    free(bt_xs);
    free(bt_xc);
    bt_xs = bt_xc = 0;
    free(mm_top);
    mm_strip = mm_buf = mm_top = 0;
    mm_pad = -1;
    mm_room = 0;
    mm_gl = 0;
    mm_sum = 0;
    free(im_ext);
    free(im_buf);
    im_ext = im_buf = 0;
    im_pad = -1;
    im_sum = 0;
    free(ic_ext);
    ic_ext = 0;
    ic_pad = -1;
    ic_sum = 0;
    free(ck_ext);
    free(ck_buf);
    free(ck_top);
    free(ck_bot);
    ck_ext = ck_buf = ck_top = ck_bot = 0;
    ck_pad = -1;
    ck_sum = 0;
    for (int s = 0; s < 2; s++) {
        free(lk_ext[s]);
        lk_ext[s] = 0;
        lk_made[s] = 0;
        free(is_ext[s]);
        is_ext[s] = 0;
    }
    free(lk_buf);
    lk_buf = 0;
    lk_pad = -1;
    lk_sum = 0;
    free(is_buf);
    free(is_pic);
    is_buf = 0;
    is_pic = 0;
    is_pad = -1;
    is_sum = 0;
    is_up = 0;
    free(en_ov);
    en_ov = 0;
    en_ov_pad = 0;
    free(hl_xs);
    free(hl_zb);
    free(en_zb);
    free(kt_zb);
    free(kt_zf);
    free(kt_zm);
    en_zb = kt_zb = 0;
    kt_zf = kt_zm = 0;
    en_zb_pad = -1;
    hl_xs = hl_zb = 0;
    hl_xs_pad = 0;
    pr_have_layers = 0;
}
/* the generators that make the rows --zoom-out shows over and under their room with the strips (hl_xs / hl_xc) */
static int ws_zrows_gen(void (*g)(int)) { return g == gen_hl || g == gen_rw || g == gen_st || g == gen_cv
                                                           || g == gen_th || g == gen_lf
                                                           || g == build_redraw || g == gen_pr
                                                           || g == gen_a5; }
/* the Iron Castle hall's strips for this frame with --zoom-out on (hl_zrows' rows over and under them) */
static const u16 *hl_zoom(int pad, int *rows)
{
    int n = 16 - ((PORT_VERSION_PAL50 ? 0 : 16) - port_zoom_top),
        under = !(room->gen == gen_a5 || room->gen == gen_pr),
        nb = PORT_VERSION_PAL50 && under ? HL_ZB : 0;   /* (the others have no rows under the picture: the game's bar
            stays there, over the actors that go on under the picture) */
    if (n > HL_ZT) n = HL_ZT;
    if (n <= 0 || !hl_xs || hl_xs_pad != pad || !strip) return strip;
    if (!hl_zb || hl_zb_pad != pad || hl_zb_n != n || hl_zb_sum != strip_sum) {
        free(hl_zb);
        hl_zb = malloc((size_t)(n + PH + HL_ZB) * 2 * pad * 2);
        if (!hl_zb) return strip;
        memcpy(hl_zb, hl_xs + (size_t)(HL_ZT - n) * 2 * pad, (size_t)n * 2 * pad * 2);
        memcpy(hl_zb + (size_t)n * 2 * pad, strip, (size_t)PH * 2 * pad * 2);
        memcpy(hl_zb + (size_t)(n + PH) * 2 * pad, hl_xs + (size_t)HL_ZT * 2 * pad, (size_t)HL_ZB * 2 * pad * 2);
        hl_zb_pad = pad;
        hl_zb_n = n;
        hl_zb_sum = strip_sum;
    }
    port_ws_band = &hl_xc[HL_ZT - n][0];
    port_ws_band_dy = -n;
    port_ws_band_h = n;
    port_ws_backdrop_dy = -n;
    *rows = n + PH;
    if (nb) {
        port_ws_band_dy2 = PH;
        port_ws_band_h2 = nb;
        *rows += nb;
    }
    port_ws_bars_off = under;
    return hl_zb;
}
/* The Iron Castle engine room (17:5, gen_en) with --zoom-out on: EN_ZT rows over and EN_ZB under the picture and its
   strips, from the finished strips and the picture as the renderer shows it (docs/PORT.md "Zoom out").  Over them
   everything the top row cuts runs straight up (the pipes, the wall's panels), so a texel is its own column's, from
   one of that column's first rows picked by a hash (the rows before the column's first fitting, and of those the ones
   within 10 of their median luminance: the collars, the rivets and the panels' seam are not repeated); the two beams that leave by the top right corner go on along their
   slope (1.117 columns a row, measured on the pipe's ridge over rows 0-30), behind the front pipe that stands there.
   Under them the floor and the skirting, whose lines all meet at (160, 154.5): a homothety about it (0.8), and the
   two front pipes that leave by the bottom straight down (their edges are vertical on rows 205-223). */
#define EN_ZT 80
#define EN_ZB 16
static u16 *en_zb;
static u16 en_zc[EN_ZT + EN_ZB][PW];
static int en_zb_pad = -1, en_zb_n;
static u32 en_zb_sum;
static u16 en_zs(int pad, int x, int r)                   /* the scene at picture column x (the strips: < 0, >= PW) */
{
    r = clampi(r, 0, PH - 1);
    x = clampi(x, -pad, PW + pad - 1);
    return x < 0 ? strip[(size_t)r * 2 * pad + pad + x] : x >= PW ? strip[(size_t)r * 2 * pad + pad + x - PW] : pic[r][x];
}
/* Colour of one pixel of the engine room above the picture, for the camera zoomed out. */
static u16 en_ztop(int pad, int x, int y)
{
    static const short RR[][3] = { { 0, 24, 20 }, { 52, 72, 13 }, { 140, 159, 10 }, { 271, 299, 4 }, { 0, PW - 1, 7 } };
    int front = x >= 343 && x <= 381,                     /* the front pipe of the right strip */
        cx = x, R = 14;
    long long x0 = (long long)x * 256 + 286 * y;
    if (!front && x0 >= 299 * 256 + 128 && x0 <= 342 * 256 + 128) {      /* the beams */
        int r = (int)(hash3(x, y, 0x3d) & 1),
            c = (int)((x0 - 286 * r + 128) >> 8);
        if (c < PW + pad) return en_zs(pad, c, r);
    }
    if (!front && x >= 300 && x <= 342) {                 /* (behind the beams' first rows: the wall) */
        if (x >= PW && pad >= 104) cx = 383 + (x - PW) % 20;
        else {
            cx = 289 + (x - 300) % 7;
            R = 2;
        }
    }
    if (cx >= 0 && cx < PW && R == 14)
        for (int i = 0;; i++)
            if (cx >= RR[i][0] && cx <= RR[i][1]) {
                R = RR[i][2];
                break;
            }
    {   /* one of the column's rows 0..R, not an odd one (a rivet, a fitting's rim): within 10 of their median */
        int l[21], o[21], m, r = (int)(hash3(x, y, 0x3e) % (unsigned)(R + 1));
        for (int i = 0; i <= R; i++) {
            int v = lum(rgb15(en_zs(pad, cx, i))), j = i;
            l[i] = v;
            for (; j > 0 && o[j - 1] > v; j--) o[j] = o[j - 1];
            o[j] = v;
        }
        m = o[R / 2];
        for (int i = 0; i <= R; i++, r = r < R ? r + 1 : 0)
            if (abs(l[r] - m) <= 10) break;
        return en_zs(pad, cx, r);
    }
}
/* Colour of one pixel of the engine room below the picture, for the camera zoomed out. */
static u16 en_zbot(int pad, int x, int y)
{
    int c, r;
    if ((x >= 2 && x <= 63) || (x >= 259 && x <= 298)) return en_zs(pad, x, 218 + (int)(hash3(x, y, 0x3f) % 6));
    c = fdiv(160 * 256 + (x * 256 - 160 * 256) * 205 / 256 + 128, 256);
    r = (39552 + (y * 256 - 39552) * 205 / 256 + 128) >> 8;
    if (c >= 2 && c <= 63) c = 1 - (c - 2) % 24;          /* (the floor behind a front pipe: the floor on its outer side) */
    if (c >= 259 && c <= 298) c = 299 + (298 - c) % 21;
    return en_zs(pad, c, r);
}
/* Returns the engine room's rows above and below the picture for the current zoom, building them when needed. */
static const u16 *en_zoom(int pad, int *rows)
{
    int n = 16 - ((PORT_VERSION_PAL50 ? 0 : 16) - port_zoom_top),
        nb = PORT_VERSION_PAL50 ? EN_ZB : 0;
    if (n > EN_ZT) n = EN_ZT;
    if (n <= 0 || !strip) return strip;
    if (!en_zb || en_zb_pad != pad || en_zb_n != n || en_zb_sum != strip_sum) {
        free(en_zb);
        en_zb = malloc((size_t)(n + PH + EN_ZB) * 2 * pad * 2);
        en_zb_pad = -1;
        if (!en_zb) return strip;
        memcpy(en_zb + (size_t)n * 2 * pad, strip, (size_t)PH * 2 * pad * 2);
        for (int q = 0; q < n + EN_ZB; q++) {
            int y = q < n ? q - n : PH + q - n;
            u16 *d = en_zb + (size_t)(q < n ? q : q + PH) * 2 * pad;
            for (int x = -pad; x < PW + pad; x++) {
                u16 t = y < 0 ? en_ztop(pad, x, y) : en_zbot(pad, x, y);
                if (x < 0) d[pad + x] = t;
                else if (x >= PW) d[pad + x - PW] = t;
                else en_zc[q < n ? EN_ZT - n + q : EN_ZT + q - n][x] = t;
            }
        }
        en_zb_pad = pad;
        en_zb_n = n;
        en_zb_sum = strip_sum;
    }
    port_ws_band = &en_zc[EN_ZT - n][0];
    port_ws_band_dy = -n;
    port_ws_band_h = n;
    port_ws_backdrop_dy = -n;
    *rows = n + PH;
    if (nb) {
        port_ws_band_dy2 = PH;
        port_ws_band_h2 = nb;
        *rows += nb;
    }
    port_ws_bars_off = 1;
    return en_zb;
}
/* The Witch's hut (18:2, gen_kt) with --zoom-out on: KT_ZT rows over and KT_ZB under the picture and its strips, from
   the finished strips and the picture (docs/PORT.md "Zoom out").  The top row cuts seven straight things, which go on
   along their own slopes (KT_B: the span on row 0 and the columns a row up, measured on the picture: the two beams
   of the A frame by their lit ridges over 40 rows, the rafters by their edges), the nearer ones over the others; the
   two short rafters under the tie beam only between the A frame's beams (they end behind them).  The rest is the
   cork wall: a texel from the 13 x 6 texels around its column on rows 0-5, near their median (so the wall keeps its
   light from place to place and no column is drawn out), the baskets' strings (dark one-column lines found on rows
   0-5) straight up, and the lit part of the right wall keeps its round edge (an arc of radius 390 about (56, 125),
   fitted on rows 2-120).  Under the picture the sand the same way from rows 218-223, and the A frame's feet along
   their slopes. */
#define KT_ZT 80
#define KT_ZB 16
typedef struct { short a, b, k, in; } KtBand;             /* row-0 columns a..b, 1/256 column a row up, 1: inside the A */
static const KtBand KT_B[] = { { 48, 83, 225, 0 }, { 243, 284, -207, 0 }, { 84, 116, -154, 1 }, { 191, 209, 90, 1 },
                               { -72, 12, -384, 0 }, { 285, 343, 384, 0 }, { 161, 164, 0, 0 } };
#define KT_NB ((int)(sizeof KT_B / sizeof KT_B[0]))
static const KtBand KT_F[] = { { -143, -106, 225, 0 }, { 434, 466, -219, 0 } };   /* the feet on row 223 (a row down: -k) */
static u16 *kt_zb;
static u16 kt_zc[KT_ZT + KT_ZB][PW];
static int kt_zb_n;
static u32 kt_zb_sum;
static unsigned char *kt_zf;                              /* per column: 1 a string on rows 0-5 */
static unsigned char *kt_zm;                              /* per column: the median luminance around it, top; bottom */
static int kt_zl(int pad, int x, int r) { return lum(rgb15(en_zs(pad, x, r))); }
/* Finds the list entry that column c belongs to; -1 when none. */
static int kt_under(const KtBand *b, int n, int c)
{
    for (int i = 0; i < n; i++)
        if (c >= b[i].a && c <= b[i].b) return 1;
    return 0;
}
/* a texel of the wall (top = 1) or of the sand around column cx */
static u16 kt_grain(int pad, int cx, int x, int y, int top)
{
    int r0 = top ? 0 : PH - 6, c2 = cx, r = r0;
    int m = kt_zm[(top ? 0 : PW + 2 * pad) + pad + clampi(cx, -pad, PW + pad - 1)];
    for (int t = 0; t < 6; t++) {
        u32 h = hash3(x * 7 + t, y, 0x4b);
        c2 = clampi(cx + (int)((h >> 8) % 13) - 6, -pad, PW + pad - 1);
        r = r0 + (int)((h >> 16) % 6);
        if (top ? !kt_zf[pad + c2] && !kt_under(KT_B, KT_NB, c2) : !kt_under(KT_F, 2, c2))
            if (abs(kt_zl(pad, c2, r) - m) <= 22) break;
    }
    return en_zs(pad, c2, r);
}
/* Colour of one pixel of the Witch's Hut kitchen above the picture. */
static u16 kt_ztop(int pad, int x, int y)
{
    u32 h = hash3(x, y, 0x4a);
    int cx = x;
    for (int i = 0; i < KT_NB; i++) {
        const KtBand *b = &KT_B[i];
        int x0 = x * 256 + b->k * y, r = (int)(h % (b->k ? 4u : 6u));
        if (x0 < b->a * 256 - 128 || x0 > b->b * 256 + 128) continue;
        if (b->in && (x * 256 <= 83 * 256 - 225 * y || x * 256 >= 243 * 256 + 207 * y)) continue;
        cx = fdiv(x0 - b->k * r + 128, 256);
        if (cx < -pad || cx >= PW + pad) break;
        return en_zs(pad, cx, r);
    }
    cx = x;
    if (x > 300) {                                        /* (the lit wall's edge: the same distance from its arc) */
        int c = x + (int)hl_isqrt(390LL * 390 - 125LL * 125) - (int)hl_isqrt(390LL * 390 - (long long)(125 - y) * (125 - y));
        if (c >= 380) cx = c;
    }
    cx = clampi(cx, -pad, PW + pad - 7);
    if (x * 256 < 48 * 256 - 225 * y && x * 256 - 384 * y > 12 * 256) {     /* (over the left rafter: the lit wall between it and the
                                                            A frame, columns 14-44 of row 0; under it the wall in
                                                            its shadow) */
        cx = 20 + (int)((h >> 8) % 21);
    } else if (x > -72 && x * 256 < 48 * 256 - 225 * y) cx = pad >= 126 ? -90 - (int)((h >> 8) % 30) : 118 + (int)((h >> 8) % 42);
    if (kt_under(KT_B, KT_NB - 1, cx)) {                  /* (behind a beam on row 0: the wall next to it) */
        if (cx >= 84 && cx <= 116) cx = 118 + (int)((h >> 8) % 10);    /* (the short rafters: the wall by them) */
        else if (cx >= 191 && cx <= 209) cx = 180 + (int)((h >> 8) % 10);
        else if (cx < 118 && pad >= 126) cx = -90 - (int)((h >> 8) % 30);
        else if (cx > 209 && pad >= 62) cx = 350 + (int)((h >> 8) % 30);
        else cx = 118 + (int)((h >> 8) % 42);
    }
    if (kt_zf[pad + cx]) return en_zs(pad, cx, (int)(h % 6));
    return kt_grain(pad, cx, x, y, 1);
}
/* Colour of one pixel of the Witch's Hut kitchen below the picture. */
static u16 kt_zbot(int pad, int x, int y)
{
    u32 h = hash3(x, y, 0x4c);
    int cx = x;
    for (int i = 0; i < 2; i++) {
        const KtBand *b = &KT_F[i];
        int x0 = x * 256 + b->k * (y - (PH - 1)), r = (int)(h % 4);
        if (x0 < b->a * 256 - 128 || x0 > b->b * 256 + 128) continue;
        cx = fdiv(x0 + b->k * r + 128, 256);
        if (cx < -pad || cx >= PW + pad) break;
        return en_zs(pad, cx, PH - 1 - r);
    }
    cx = x;
    if (kt_under(KT_F, 2, cx)) cx = cx < 0 ? -105 + (int)((h >> 8) % 20) : 433 - (int)((h >> 8) % 20);
    return kt_grain(pad, cx, x, y, 0);
}
/* Returns the kitchen's rows above and below the picture for the current zoom, building them when needed. */
static const u16 *kt_zoom(int pad, int *rows)
{
    int n = 16 - ((PORT_VERSION_PAL50 ? 0 : 16) - port_zoom_top),
        nb = PORT_VERSION_PAL50 ? KT_ZB : 0,
        w = PW + 2 * pad;
    if (n > KT_ZT) n = KT_ZT;
    if (n <= 0 || !strip) return strip;
    if (!kt_zb || en_zb_pad != pad || kt_zb_n != n || kt_zb_sum != strip_sum) {
        free(kt_zb);
        free(kt_zf);
        free(kt_zm);
        kt_zb = malloc((size_t)(n + PH + KT_ZB) * 2 * pad * 2);
        kt_zf = calloc((size_t)w, 1);
        kt_zm = calloc((size_t)w, 2);
        en_zb_pad = -1;
        if (!kt_zb || !kt_zf || !kt_zm) return strip;
        for (int c = -pad; c < PW + pad; c++) {           /* the strings; the medians */
            int dark = 0, lit = 0;
            for (int part = 0; part < 2; part++) {
                int v[78], nv = 0;
                for (int r = 0; r < 6; r++)
                    for (int d = -6; d <= 6; d++) {
                        int l = kt_zl(pad, clampi(c + d, -pad, PW + pad - 1), (part ? PH - 6 : 0) + r), j = nv++;
                        for (; j > 0 && v[j - 1] > l; j--) v[j] = v[j - 1];
                        v[j] = l;
                    }
                kt_zm[part * w + pad + c] = (unsigned char)v[39];
            }
            for (int r = 0; r < 6 && c - 2 >= -pad && c + 2 < PW + pad; r++) {
                dark += kt_zl(pad, c, r) <= 36;
                lit += kt_zl(pad, c - 2, r) + kt_zl(pad, c + 2, r);
            }
            kt_zf[pad + c] = dark >= 5 && lit >= 45 * 12 && !kt_under(KT_B, KT_NB - 1, c);
        }
        memcpy(kt_zb + (size_t)n * 2 * pad, strip, (size_t)PH * 2 * pad * 2);
        for (int q = 0; q < n + KT_ZB; q++) {
            int y = q < n ? q - n : PH + q - n;
            u16 *d = kt_zb + (size_t)(q < n ? q : q + PH) * 2 * pad;
            for (int x = -pad; x < PW + pad; x++) {
                u16 t = y < 0 ? kt_ztop(pad, x, y) : kt_zbot(pad, x, y);
                if (x < 0) d[pad + x] = t;
                else if (x >= PW) d[pad + x - PW] = t;
                else kt_zc[q < n ? KT_ZT - n + q : KT_ZT + q - n][x] = t;
            }
        }
        en_zb_pad = pad;
        kt_zb_n = n;
        kt_zb_sum = strip_sum;
    }
    port_ws_band = &kt_zc[KT_ZT - n][0];
    port_ws_band_dy = -n;
    port_ws_band_h = n;
    port_ws_backdrop_dy = -n;
    *rows = n + PH;
    if (nb) {
        port_ws_band_dy2 = PH;
        port_ws_band_h2 = nb;
        *rows += nb;
    }
    port_ws_bars_off = 1;
    return kt_zb;
}
/* build() through the cache (ws_cache): the strips, and what later frames read next to them (AREA17 s5's front
   texels, AREA11 s1's fixed columns), keyed by the picture, its over pieces and the layers the room's generator
   reads */
static void build_cached(int pad)
{
    int ri = (int)(room - ROOMS),
        mirror = enabled == 2 && room->gen == build_redraw,
        np;
    u32 fl = (u32)shown_gl | (u32)mirror << 1,
        h = wsc_hash(strip_sum, pic_ov, sizeof *pic_ov * PH);
    char tag[16];
    WsCPart p[4];
    size_t n = (size_t)2 * pad * PH * 2;
    if (room->gen == gen_pr && pr_have_layers)
        h = wsc_hash(wsc_hash(h, pr_W, sizeof *pr_W * PH), pr_ray, sizeof *pr_ray * PH);
    if (room->gen == gen_en) h = wsc_hash(h, en_bk, sizeof *en_bk * PH);
    snprintf(tag, sizeof tag, "strip%d", ri);
    free(strip);
    strip = calloc(n / 2, 2);
    strip_pad = pad;
    if (room->gen == gen_en) {
        free(en_ov);
        en_ov = calloc(n / 2, 2);
        en_ov_pad = pad;
    }
    np = 0;
    p[np].p = strip;
    p[np++].n = n;
    if (room->gen == gen_en) {
        p[np].p = en_ov;
        p[np++].n = n;
    }
    if (room->gen == gen_lf) {
        p[np].p = lf_fix;
        p[np++].n = sizeof lf_fix;
    }
    if (room->gen == gen_kt) {
        p[np].p = kt_fix;
        p[np++].n = sizeof kt_fix;
    }
    if (ws_zrows_gen(room->gen)) {   /* (the rows --zoom-out shows over and
                                                            under) */
        free(hl_xs);
        hl_xs = calloc((size_t)2 * pad * HL_ZR, 2);
        hl_xs_pad = pad;
        if (hl_xs) {
            p[np].p = hl_xs;
            p[np++].n = (size_t)2 * pad * HL_ZR * 2;
            p[np].p = hl_xc;
            p[np++].n = sizeof hl_xc;
        }
    }
    if (strip && (room->gen != gen_en || en_ov) && wsc_get(tag, room->area, room->sec, pad, h, fl, p, np)) return;
    build(pad);
    if (!strip || (room->gen == gen_en && (!en_ov || en_ov_pad != pad))) return;
    p[0].p = strip;
    if (room->gen == gen_en) p[1].p = en_ov;
    wsc_put(tag, room->area, room->sec, pad, h, fl, p, np);
}
static const u16 *backdrop(const u16 *vram, int pad, int x, int y, int w, int h, int u, int v, int tx, int ty,
                           int depth, int cx, int cy, int *rows);
/* (the work tables of what this call made go when it returns; out of memory in this room: no strips until it
   changes) */
const u16 *port_ws_backdrop(const u16 *vram, int pad, int x, int y, int w, int h, int u, int v, int tx, int ty,
                            int depth, int cx, int cy, int *rows)
{
    const u16 *s;
    size_t peak = ws_heap_peak;
    unsigned long long t0 = port_verbose ? port_time_us() : 0;
    if (ws_heap_failed) return 0;
    ws_on_room(backdrop_reset);
    ws_cache_last = -1;
    /* the rooms' tests are in PAL frame rows: the 256-line frame shows the 224-line pictures from row 16, a 224-line
       build (USA, JP) from row 0 */
    s = backdrop(vram, pad, x, y + (PORT_VERSION_PAL50 ? 0 : 16), w, h, u, v, tx, ty, depth, cx, cy, rows);
    if (port_verbose && (ws_heap_peak > peak || ws_cache_last > 0)) {   /* (a generation, or strips from the cache: the
                                                                          time and the tables it needed) */
        u8 *g = port_ram_ptr(PORT_A_GAME);
        port_printf("[ws] strips AREA%02d s%d: %d ms, heap peak %u KB%s\n", *(u16 *)g, *(u16 *)(g + 2),
                    (int)((port_time_us() - t0) / 1000), (unsigned)(ws_heap_peak >> 10),
                    ws_cache_last == 1 ? " (from the cache in memory)"
                    : ws_cache_last == 2 ? " (from the cache on disk)"
                    : ws_cache_last == 0 ? " (made)" : "");
    }
    ws_free(WS_GEN);
    return ws_heap_failed ? 0 : s;
}
/* Recognises the room by its picture in VRAM and returns the strips to draw at its sides, or 0. */
static const u16 *backdrop(const u16 *vram, int pad, int x, int y, int w, int h, int u, int v, int tx, int ty,
                           int depth, int cx, int cy, int *rows)
{
    const Room *r = 0;
    if (enabled < 0) {
        const char *e = getenv("PORT_WS_BACKDROP");
        enabled = e && *e >= '1' && *e <= '3' ? *e - '0' : port_ws_backdrop_on;
    }
    port_ws_backdrop_dy = 0;
    port_ws_backdrop_side = 3;
    port_ws_band = 0;
    port_ws_band_h = 0;
    port_ws_band_h2 = 0;
    port_ws_bars_off = 0;
    if (enabled && pad > 0 && depth == 1 && cx == 128 && (cy == 510 || cy == 511)) {   /* AREA06 s1 / s2 (mm_take) */
        u8 *g = port_ram_ptr(PORT_A_GAME);
        int a = *(u16 *)(g + 0),
            sc = *(u16 *)(g + 2);
        for (int i = 0; i < NROOMS; i++)
            if ((ROOMS[i].h == MM_H1 || ROOMS[i].h == MM_H2) && ROOMS[i].area == a && ROOMS[i].sec == sc)
                return room_enabled(&ROOMS[i]) ? mm_take(vram, pad, sc, x, y, w, h, u, v, tx, ty, cy, rows) : 0;
    }
    /* AREA17 s2 (im_take) */
    if (enabled && pad > 0 && depth == 1 && cx == 128 && cy == 511 && tx == 128 && w == 256 && h == PH) {
        u8 *g = port_ram_ptr(PORT_A_GAME);
        int a = *(u16 *)(g + 0),
            sc = *(u16 *)(g + 2);
        for (int i = 0; i < NROOMS; i++)
            if (ROOMS[i].h == IM_H && ROOMS[i].area == a && ROOMS[i].sec == sc)
                return room_enabled(&ROOMS[i]) ? im_take(vram, pad, x, y, w, h, u, v, tx, ty, rows) : 0;
    }
    /* AREA17 s1 (ic_take) */
    if (enabled && pad > 0 && !x && w == 256 && h == 256 && !u && !v && tx == 128 && !ty && depth == 1 && cx == 128
        && cy == 511) {
        u8 *g = port_ram_ptr(PORT_A_GAME);
        int a = *(u16 *)(g + 0),
            sc = *(u16 *)(g + 2);
        for (int i = 0; i < NROOMS; i++)
            if (ROOMS[i].h == IC_HM && ROOMS[i].area == a && ROOMS[i].sec == sc)
                return room_enabled(&ROOMS[i]) ? ic_take(vram, pad, y, rows) : 0;
    }
    /* AREA09 s2 (ck_take) */
    if (enabled && pad > 0 && w == 256 && h == 256 && !u && !v && tx == 128 && !ty && depth == 1 && cx == 128
        && cy == 511) {
        u8 *g = port_ram_ptr(PORT_A_GAME);
        int a = *(u16 *)(g + 0),
            sc = *(u16 *)(g + 2);
        for (int i = 0; i < NROOMS; i++)
            if (ROOMS[i].h == CK_HM && ROOMS[i].area == a && ROOMS[i].sec == sc)
                return room_enabled(&ROOMS[i]) ? ck_take(vram, pad, x, y, rows) : 0;
    }
    /* AREA09 s1, the island (is_take) */
    if (enabled && pad > 0 && w == 256 && h == 256 && !u && !v && !tx && ty == 256 && depth == 1 && cx == 128
        && cy == 510) {
        u8 *g = port_ram_ptr(PORT_A_GAME);
        int a = *(u16 *)(g + 0),
            sc = *(u16 *)(g + 2);
        for (int i = 0; i < NROOMS; i++)
            if (ROOMS[i].h == IS_HM && ROOMS[i].area == a && ROOMS[i].sec == sc && room_enabled(&ROOMS[i])) {
                const u16 *st = is_take(vram, pad, x, y, rows);
                if (st) return st;
            }
    }
    /* AREA09 s1 (lk_take) */
    if (enabled && pad > 0 && y == 4 && w == 256 && h == 256 && !u && !v && !tx && ty == 256 && depth == 1 && cx == 128
        && cy == 510) {
        u8 *g = port_ram_ptr(PORT_A_GAME);
        int a = *(u16 *)(g + 0),
            sc = *(u16 *)(g + 2);
        for (int i = 0; i < NROOMS; i++)
            if (ROOMS[i].h == LK_HM && ROOMS[i].area == a && ROOMS[i].sec == sc)
                return room_enabled(&ROOMS[i]) ? lk_take(vram, pad, x, rows) : 0;
    }
    if (enabled && pad > 0 && x == 0 && w == 256 && !u && !v && !ty && depth == 1 && cx == 128 && cy == 511
        && (tx == 128 || tx == 256 || tx == 384)) {     /* a tall picture's set (AREA16 s4: tw_take) */
        u8 *g = port_ram_ptr(PORT_A_GAME);
        int a = *(u16 *)(g + 0),
            sc = *(u16 *)(g + 2);
        for (int i = 0; i < NROOMS; i++)
            if (ROOMS[i].h == TW_H && ROOMS[i].area == a && ROOMS[i].sec == sc) {
                if (!room_enabled(&ROOMS[i])) return 0;
                room = &ROOMS[i];
                return tw_take(vram, pad, y, tx, rows);
            }
    }
    if (!enabled || pad <= 0 || x != 0 || y != 16 || w != 256 || u || v || tx != 128 || ty || depth != 1
        || cx != 128 || cy != 511) return 0;
    {
        u8 *g = port_ram_ptr(PORT_A_GAME);
        int a = *(u16 *)(g + 0),
            sc = *(u16 *)(g + 2);
        u32 s = 0;
        for (int i = 0; i < NROOMS && !r; i++) {
            const Room *q = &ROOMS[i];
            if ((q->garea ? q->garea : q->area) != a || (q->garea ? q->gsec : q->sec) != sc || q->h != h) continue;
            room = q;
            s = grab(vram, cx, cy);
            if (ws_heap_failed) return 0;
            if (!q->is || q->is()) r = q;
        }
        if (!r || !room_enabled(r)) return 0;
        room = r;
        if (!strip || strip_pad != pad || s != strip_sum || shown_gl != ws_gl()) {
            strip_sum = s;
            shown_gl = ws_gl();
            build_cached(pad);
            /* research: the picture, raw 15-bit LE */
            {
                const char *e = getenv("PORT_WS_BACKDROP_DUMP");
                FILE *f = e ? fopen(e, "wb") : 0;
                if (f) {
                    for (int yy = 0; yy < PH; yy++)
                        for (int xx = 0; xx < PW; xx++) {
                            u8 b[2] = { (u8)pic[yy][xx], (u8)(pic[yy][xx] >> 8) };
                            fwrite(b, 1, 2, f);
                        }
                    /* then the over pieces' opaque texels, one byte each */
                    fwrite(pic_ov, 1, (sizeof *pic_ov * (PH)), f);
                    /* (and that room's back layer) */
                    if (room->gen == gen_en) fwrite(en_bk, 1, (sizeof *en_bk * (PH)), f);
                    fclose(f);
                }
            }
        }
    }
    *rows = PH;
    if (room->gen == gen_bt && port_zoom_top > 0) return bt_zoom(pad, rows);
    /* (the Small Strange Room: the game's two bars are filled without the zoom too) */
    if (ws_zrows_gen(room->gen) && (port_zoom_top > 0 || (PORT_VERSION_PAL50 && room->gen == build_redraw)))
        return hl_zoom(pad, rows);
    if (room->gen == gen_en && port_zoom_top > 0) return en_zoom(pad, rows);
    if (room->gen == gen_kt && port_zoom_top > 0) return kt_zoom(pad, rows);
    return strip;
}
/* The strips' texels that stand in front of the actors (bit 15 set, 0 = none; laid out as the strips), when the
   textured quad the game is about to draw (its page and first texel) is the first of the room's front pieces and
   the room's strips are the ones laid this frame (shims/gpu.c checks that); else 0.  AREA17 s5 (gen_en). */
const u16 *port_ws_backdrop_over(int pad, int tx, int u, int v)
{
    if (!room || room->gen != gen_en || !strip || strip_pad != pad || !en_ov || en_ov_pad != pad) return 0;
    return tx == EN_Q[13].tx && u == EN_Q[13].u && v == EN_Q[13].v ? en_ov : 0;
}
/* 1 when a textured quad whose first texel is (tx, u, v) is one of this room's parts drawn again over the actors
   (Room.over): shims/gpu.c stops those at the picture's last row when rows are laid under it (--zoom-out) */
int port_ws_front_piece(int tx, int u, int v)
{
    if (!room || !strip) return 0;
    for (int i = 0; i < 6 && room->over[i].w; i++)
        if (room->over[i].tx == tx && room->over[i].u == u && room->over[i].v == v) return 1;
    return 0;
}
/* Texels of the picture itself to draw again (bit 15 set; 0 = leave), *w columns from the picture's column *x, PH
   rows, when the game is about to draw that textured quad over the picture; else 0.  AREA11 s1 (lf_fix). */
const u16 *port_ws_backdrop_fix(int tx, int u, int v, int *x, int *w)
{
    if (!room || room->gen != gen_lf || !strip || tx != 256 || u != 64 || v != 0) return 0;
    *x = 318;
    *w = 2;
    return &lf_fix[0][0];
}
/* Texels of the picture itself to draw again over it (bit 15 set; 0 = leave), *w x *h from the picture's (*x, *y),
   when the game has just drawn that sprite of the picture and the room's strips are the ones laid this frame
   (shims/gpu.c checks that); else 0.  AREA18 s2 (kt_fix: the chimney's top). */
const u16 *port_ws_backdrop_patch(int tx, int u, int v, int sw, int *x, int *y, int *w, int *h)
{
    if (!room || room->gen != gen_kt || !strip || tx != 256 || u || v || sw != 64) return 0;
    *x = KTT_PX;
    *y = KTT_PY;
    *w = KTT_PW;
    *h = KTT_PH;
    return &kt_fix[0][0];
}
/* AREA09 s1 with the island's strips on (ws_backdrop_island.inc): the columns an object sprite's quad moves left,
   for the foreground ledge's two quads (drawObjectSprite; else 0) */
int port_ws_island_fg(int tpage, int clut, int uv)
{
    extern int port_widescreen;
    u8 *g;
    int a, sc;
    if (port_widescreen <= 0 || !is_fg_face(tpage, clut, uv)) return 0;
    if (enabled < 0) {
        const char *e = getenv("PORT_WS_BACKDROP");
        enabled = e && *e >= '1' && *e <= '3' ? *e - '0' : port_ws_backdrop_on;
    }
    if (!enabled) return 0;
    g = port_ram_ptr(PORT_A_GAME);
    a = *(u16 *)(g + 0);
    sc = *(u16 *)(g + 2);
    for (int i = 0; i < NROOMS; i++)
        if (ROOMS[i].h == IS_HM && ROOMS[i].area == a && ROOMS[i].sec == sc && room_enabled(&ROOMS[i]))
            return port_widescreen;
    return 0;
}
#else
/* Test program: builds a room's strips from a VRAM dump and writes the result as an image. */
int main(int argc, char **argv)
{
    if (!ws_need_main()) return 0;
    FILE *f;
    int pad;
    int a = 2,
        sc = 5;
    /* the room, default 2:5 */
    if (argc > 1 && sscanf(argv[1], "%d:%d", &a, &sc) == 2) {
        argc--;
        argv++;
    }
    for (int i = 0; i < NROOMS; i++)
        if (ROOMS[i].area == a && ROOMS[i].sec == sc) {
            room = &ROOMS[i];
            break;
        }
    if (room && room->h == TW_H) return tw_main(argc, argv);   /* (a 672-row picture: rooms2.inc) */
    if (room && room->h == IM_H) return im_main(argc, argv);   /* (a 640-column picture: ws_backdrop_ironmain.inc) */
    if (!room || argc < 4 || !(f = fopen(argv[1], "rb"))) {
        fprintf(stderr, "usage: wsb [AREA:SECTION] PIC.raw PAD OUT.ppm [mirror]\n");
        return 1;
    }
    for (int y = 0; y < PH; y++)
        for (int x = 0; x < PW; x++) {
            u8 b[2];
            if (fread(b, 1, 2, f) != 2) return 1;
            pic[y][x] = (u16)(b[0] | b[1] << 8);
        }
    /* (older dumps: none) */
    if (fread(pic_ov, 1, (sizeof *pic_ov * (PH)), f) != (sizeof *pic_ov * (PH)))
        memset(pic_ov, 0, (sizeof *pic_ov * (PH)));
    if (fread(en_bk, 1, (sizeof *en_bk * (PH)), f) != (sizeof *en_bk * (PH))) memset(en_bk, 0, (sizeof *en_bk * (PH)));
    fclose(f);
    pad = atoi(argv[2]);
    enabled = argc > 4 ? 2 : 1;
    shown_gl = getenv("WSB_GL") != 0;                    /* as drawn by the OpenGL renderer (gen_th) */
    build(pad);
    if (getenv("WSB_INFO"))
        fprintf(stderr, "side_k %d %d floor_fit L %d-%d R %d-%d\n", side_k[0], side_k[1], floor_fit[0][0],
                floor_fit[0][1], floor_fit[1][0], floor_fit[1][1]);
    if (!strip || !(f = fopen(argv[3], "wb"))) return 1;
    fprintf(f, "P6 %d %d 255\n", PW + 2 * pad, PH);
    for (int y = 0; y < PH; y++)
        for (int x = 0; x < PW + 2 * pad; x++) {
            u16 c = x < pad ? strip[(size_t)y * 2 * pad + x]
                    : x >= pad + PW ? strip[(size_t)y * 2 * pad + x - PW]
                    : pic[y][x - pad];
            u8 rgb[3] = { (u8)(r5(c) << 3), (u8)(g5(c) << 3), (u8)(b5(c) << 3) };
            fwrite(rgb, 1, 3, f);
        }
    fclose(f);
    {
        u32 h = 2166136261u;
        for (size_t i = 0; i < (size_t)2 * pad * PH; i++) h = (h ^ strip[i]) * 16777619u;
        printf("strip hash %08x\n", h);
    }
    return 0;
}
#endif
