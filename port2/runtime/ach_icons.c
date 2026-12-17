/*
 * ach_icons.c - the achievements' own pictures, made like Steam's (port only)
 *
 * Why: the user wants every achievement to have its own picture and to look like the icons of the Steam edition
 * (2026-12-17, "recreado pixel a pixel o lo más parecido"); the event icons of the pause menu were shared and small.
 *
 * What: a 128 x 128 picture per achievement (port_ach_art), made the first time it is needed from the player's disc:
 *   - Steam's twenty sprite icons: the same game sprite (an Evil Pig, the pants, the vitality ring, Tomba laughing,
 *     an event icon, the Math Bead, the exp gauge's ball and "10"...) with a one-pixel black edge, scaled and placed
 *     as in Steam's icon (the scale and place were measured on Steam's icons: ICON[] below), over a pink background
 *     drawn here: the base pink, rows of "TOMBA!" in Luckiest Guy (light pink, a dark pink edge, a pale halo,
 *     tilted) and small hearts;
 *   - the platinum "Me! Tomba!" (the port's own, Steam has none): Tomba cheering on a silver version of the pattern
 *     in a gold ring;
 *   - the eleven of Steam that are scenes of the game: not made yet (the event icon on the pattern meanwhile).
 * The sprites' place on the disc comes from tools/ach_icon_table.py (ach_icon_parts.inc: names and offsets only).
 * A file the disc lacks leaves that picture out (port_ach_art returns 0) and the callers draw the event icon.
 *
 * Tests: --ach-icons-dump DIR writes every picture (art_NN.rgba, 128 x 128 RGBA) and every sprite before scaling
 * (spr_NN.rgba: u16 w, u16 h, then RGBA) and quits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port_runtime.h"
#include "panel_assets.h"

#define S 128   /* the picture's side */

typedef struct {
    unsigned char res;
    unsigned short stride;
    unsigned off;
    unsigned char sh, w, h;
    short x, y;
    unsigned char cres;
    unsigned short coff;
} AipPart;
typedef struct {
    unsigned char w, h, first, n;
} AipFrame;
#include "ach_icon_parts.inc"
enum { F_PANTS, F_VITALITY, F_TOMBA, F_PIG_FIRE, F_PIG_GHOST, F_PIG_MOUSE, F_PIG_STORM, F_PIG_WATER, F_PIG_FOREST,
       F_PIG_JUNGLE, F_PIG_REAL };

/* where the sprite comes from */
enum { SRC_NONE, SRC_SPR, SRC_WPP, SRC_EVENT, SRC_ITEM, SRC_EXP, SRC_FRUIT, SRC_PLAT };
typedef struct {
    unsigned char src;
    short n;          /* SPR: AIP_FRAMES index; WPP: Tomba's frame; EVENT / ITEM: its number; EXP: the colour */
    short k;          /* the scale: pixels of Steam's 256 px icon per sprite pixel, in 1/100 */
    short x, y;       /* the sprite's top left in Steam's 256 px icon */
    signed char sx, sy;   /* Steam's black shadow: the sprite's shape drawn this far right / down under it (0, 0: none),
                             256 px units */
    unsigned char flip;   /* 1: mirrored (Steam's laugh) */
} Icon;
/* in the order of achievements.c list[] (= the order of Steam's page); scale, place and shadow measured on Steam's
   icons (256 px): the sprite's colours against Steam's, the best of a search over scale and place */
static const Icon ICON[32] = {
    {SRC_NONE}, {SRC_NONE}, {SRC_NONE}, {SRC_NONE}, {SRC_NONE},   /* fog .. seven dwarves: scenes */
    {SRC_WPP, 190, 1020, -61, 10, 0, 0, 1},                        /* laugh (mirrored) */
    {SRC_WPP, 233, 1030, -22, -32, 0, 0},                          /* pout */
    {SRC_NONE}, {SRC_NONE}, {SRC_NONE},                            /* civilized world, ready set go, phoenix */
    {SRC_EVENT, 28, 768, 35, 66, 0, 0},                               /* animal dash */
    {SRC_EVENT, 8, 768, 35, 66, 0, 0},                                /* be like water */
    {SRC_EVENT, 153, 768, 35, 66, 0, 0},                              /* deep blue */
    {SRC_NONE}, {SRC_NONE},                                        /* gold medal, golden items */
    {SRC_SPR, F_PANTS, 767, 43, 62, 0, 0},                            /* shred threads */
    {SRC_ITEM, 76, 1350, 47, 47, 0, 0},   /* (Steam's bead is drawn anew, rounder: ours as big) */                                /* math lessons */
    {SRC_NONE},                                                    /* green thumb */
    {SRC_EXP, 0, 764, 51, 63, 0, 0},                                  /* fire fighter */
    {SRC_EXP, 1, 762, 51, 63, 0, 0},                                  /* wind walker */
    {SRC_EXP, 2, 768, 51, 62, 0, 0},                                  /* water dancer */
    {SRC_FRUIT, 0, 508, 15, 16, 0, 0},                         /* cat's nine lives */
    {SRC_SPR, F_TOMBA, 707, 42, 43, 0, 0},                            /* eventful evening */
    {SRC_SPR, F_PIG_FIRE, 324, 12, 8, 10, 0},
    {SRC_SPR, F_PIG_GHOST, 328, 6, 47, 10, 0},
    {SRC_SPR, F_PIG_MOUSE, 330, 47, 40, 10, 0},
    {SRC_SPR, F_PIG_STORM, 328, 50, 53, 10, 0},
    {SRC_SPR, F_PIG_WATER, 334, 44, 12, 10, 0},
    {SRC_SPR, F_PIG_FOREST, 334, 44, 22, 10, 0},
    {SRC_SPR, F_PIG_JUNGLE, 333, 51, 48, 10, 0},
    {SRC_SPR, F_PIG_REAL, 322, 31, 0, 10, 0},
    {SRC_PLAT, 0, 0, 0, 0, 1},                                     /* Me! Tomba! */
};

/* ---- disc files (the USA disc names two of them otherwise) */
static const char *disc_name(const char *n) {
#if PORT_VERSION_USA
    if (!strcmp(n, "SYSTEM/A10003.GAM")) return "SYSTEM/A00003.GAM";
    if (!strcmp(n, "AREA00/A004.000")) return "AREA00/A005.000";
#endif
    return n;
}
static unsigned char *files[sizeof AIP_FILES / sizeof AIP_FILES[0]];
static unsigned file_n[sizeof AIP_FILES / sizeof AIP_FILES[0]];
static const unsigned char *aip_file(int i, unsigned *n) {
    if (!files[i]) files[i] = pa_read(disc_name(AIP_FILES[i]), &file_n[i]);
    *n = file_n[i];
    return files[i];
}

static unsigned c16(unsigned w) {   /* a PS1 colour as 0xAABBGGRR (5 -> 8 bits as the extractor: x8 + x / 4) */
    unsigned r = w & 31, g = w >> 5 & 31, b = w >> 10 & 31;
    r = r << 3 | r >> 2, g = g << 3 | g >> 2, b = b << 3 | b >> 2;
    return 0xFF000000u | b << 16 | g << 8 | r;
}
static unsigned rd16(const unsigned char *d, unsigned word) { return d[word * 2] | d[word * 2 + 1] << 8; }

/* ---- the sprite of one picture, before scaling: RGBA (0xAABBGGRR) at sp, spw x sph */
#define SPMAX 96
static unsigned sp[SPMAX * SPMAX];
static int spw, sph;

static int spr_frame(int f) {
    const AipFrame *fr = &AIP_FRAMES[f];
    spw = fr->w, sph = fr->h;
    for (int k = 0; k < fr->n; k++) {
        const AipPart *p = &AIP_PARTS[fr->first + k];
        unsigned n, cn;
        const unsigned char *d = aip_file(p->res, &n), *c = aip_file(p->cres, &cn);
        if (!d || !c || (p->coff + 16u) * 2 > cn) return 0;
        for (int j = 0; j < p->h; j++)
            for (int i = 0; i < p->w; i++) {
                unsigned t = p->sh + i, a = p->off + j * p->stride + t / 4, x = p->x + i, y = p->y + j;
                if ((a + 1) * 2 > n) return 0;
                unsigned ix = rd16(d, a) >> 4 * (t & 3) & 15;
                if (ix && x < (unsigned)spw && y < (unsigned)sph) sp[y * SPMAX + x] = c16(rd16(c, p->coff + ix));
            }
    }
    return 1;
}

/* Tomba's big frames (WPP: a table of flag-byte RLE items, each u16 W words, u16 H, then 4 bpp rows; tools/wpp.py),
   with his palette: AREA00/CLUT01 row 0 */
static int wpp_frame(int f) {
    unsigned n, cn, o0, o1;
    const unsigned char *d, *c;
    static unsigned char out[4 + 64 * 2 * SPMAX];
    unsigned on = 0;
    int fi = -1;
    for (int i = 0; i < (int)(sizeof AIP_FILES / sizeof AIP_FILES[0]); i++)
        if (!strcmp(AIP_FILES[i], "AREA00/CLUT01.GAM")) fi = i;
    d = pa_read(disc_name("AREA00/A004.000"), &n);
    c = fi >= 0 ? aip_file(fi, &cn) : 0;
    if (!d || !c || n < 8 || cn < 32) return free((void *)d), 0;
    unsigned cnt = d[0] | d[1] << 8 | d[2] << 16 | (unsigned)d[3] << 24;
    if ((unsigned)f + 1 >= cnt || 4 + 4 * (unsigned)f + 8 > n) return free((void *)d), 0;
    memcpy(&o0, d + 4 + 4 * f, 4);
    memcpy(&o1, d + 8 + 4 * f, 4);
    if (o0 >= o1 || o1 > n) return free((void *)d), 0;
    for (unsigned p = o0; p < o1 && on < sizeof out;) {   /* the RLE */
        unsigned fl = d[p++];
        for (int b = 0; b < 8 && p < o1 && on < sizeof out; b++)
            if (fl >> b & 1) {
                if (p + 1 >= o1) break;
                for (unsigned k = 0; k < d[p] && on < sizeof out; k++) out[on++] = d[p + 1];
                p += 2;
            } else out[on++] = d[p++];
    }
    free((void *)d);
    if (on < 4) return 0;
    int w = (out[0] | out[1] << 8) * 4, h = out[2] | out[3] << 8;
    if (w > SPMAX || h > SPMAX || 4 + (unsigned)(w / 2) * h > on) return 0;
    spw = w, sph = h;
    /* hair and pants share colours 9..13; the game gives the pants their own palette (CLUT row 1): from the row where
       three or more of them come back under the hair, after a row without any */
    int pants = h, gap = 0, seen = 0, armed = 0;
    for (int y = 0; y < h && pants == h; y++) {
        int k = 0;
        for (int x = 0; x < w; x++) {
            unsigned ix = out[4 + y * (w / 2) + x / 2] >> 4 * (x & 1) & 15;
            k += ix >= 9 && ix <= 13;
        }
        if (k) {
            if (seen && gap >= 1) armed = 1;
            if (armed && k >= 3) pants = y;
            seen = 1, gap = 0;
        } else gap++;
    }
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            unsigned ix = out[4 + y * (w / 2) + x / 2] >> 4 * (x & 1) & 15;
            if (ix) sp[y * SPMAX + x] = c16(rd16(c, (y >= pants && ix >= 9 && ix <= 13 ? 256 : 0) + ix));
        }
    return 1;
}

/* the panel's pieces (event / item icons, the exp gauge) drawn into sp through panel_assets */
static int pa_frame(const Icon *ic) {
    unsigned *saved_cv = pa_cv;
    int saved[6] = { pa_cw, pa_ch, pa_clip_x0, pa_clip_y0, pa_clip_x1, pa_clip_y1 }, ok = 1;
    pa_init();
    if (!pa_ok) return 0;
    pa_cv = sp, pa_cw = pa_ch = SPMAX, pa_clip_x0 = pa_clip_y0 = 0, pa_clip_x1 = pa_clip_y1 = SPMAX;
    spw = sph = 0;
    if (ic->src == SRC_EVENT) {
        ok = pa_event_icon(0, 0, ic->n, 0);
        spw = pa_event_icon_w(ic->n), sph = pa_event_icon_h(ic->n);
    } else if (ic->src == SRC_ITEM) {
        /* an item icon sits in the inventory's box (a light frame round a dark cell): the 12 x 12 inside, without
           the cell's dark colours where they touch the edge (a flood from the border) */
        static short st[16 * 16];
        int n = 0;
        pa_item_icon(-2, -2, ic->n, 0);
        for (int y = 0; y < SPMAX; y++)
            for (int x = 0; x < SPMAX; x++)
                if (x >= 12 || y >= 12) sp[y * SPMAX + x] = 0;
#define DARK(c) (((c) >> 24) && ((c) & 255) + ((c) >> 8 & 255) + ((c) >> 16 & 255) < 300)
        for (int k = 0; k < 12; k++) {
            int e[4] = { k, 11 * SPMAX + k, k * SPMAX, k * SPMAX + 11 };
            for (int j = 0; j < 4; j++)
                if (DARK(sp[e[j]]) && n < 256) st[n++] = (short)e[j], sp[e[j]] = 0;
        }
        while (n > 0) {
            int q = st[--n], x = q % SPMAX, y = q / SPMAX, nb[4] = { q - 1, q + 1, q - SPMAX, q + SPMAX };
            int okn[4] = { x > 0, x < 11, y > 0, y < 11 };
            for (int j = 0; j < 4; j++)
                if (okn[j] && DARK(sp[nb[j]]) && n < 256) sp[nb[j]] = 0, st[n++] = (short)nb[j];
        }
#undef DARK
        spw = sph = 12;
    } else if (ic->src == SRC_EXP) {
        /* the gauge's ball (the left end of the exp bar of that colour) under the status screen's "10" */
        pa_spr(0, 10, 256, 256, 8, 48, 20, 8, 336, 484 + 4 * ic->n, 0);
        pa_spr(0, 0, 256, 256, 96, 56, 16, 16, 352, 481, 0);
        spw = 20, sph = 18;
    } else if (ic->src == SRC_FRUIT) {
        /* the HUD's vitality fruit full at 16 (panel.c fruit(): its 8 segments, the middle, the 16) */
        static const unsigned char seg[4][4] = { {16, 152, 22, 33}, {32, 152, 14, 26}, {48, 152, 14, 13}, {64, 152, 22, 6} };
        for (int k = 0; k < 8; k++) {
            int j = k & 3, right = k >= 4, sx = right ? 72 - seg[j][2] - 16 : seg[j][2];
            pa_spr(sx - 14, seg[j][3] - 6, 320, 256, seg[j][0], seg[j][1], 16, 16, 368, 500, right ? PA_FLIPX : 0);
        }
        pa_spr(24 - 14, 16 - 6, 320, 256, 144, 200, 24, 24, 368, 483, 0);
        pa_spr(28 - 14, 19 - 6, 320, 256, 112, 144, 16, 16, 368, 489, 0);
        spw = 44, sph = 44;
    }
    pa_cv = saved_cv, pa_cw = saved[0], pa_ch = saved[1], pa_clip_x0 = saved[2], pa_clip_y0 = saved[3],
    pa_clip_x1 = saved[4], pa_clip_y1 = saved[5];
    return ok && spw > 0;
}

/* ---- the background: Steam's pink with rows of "TOMBA!" and small hearts */
extern void port_lg_draw(unsigned char *cov, int W, int H, const char *text, float em, float x, int base);
extern float port_lg_width(const char *text, float em);
#define WW 132
#define WH 72
static unsigned char word_a[WH * WW], word_e[WH * WW], word_h[WH * WW];   /* letters, dark edge, halo coverage */
static int word_ok;
static void dilate(const unsigned char *src, unsigned char *dst, int r) {   /* coverage spread over a disc of radius r */
    for (int y = 0; y < WH; y++)
        for (int x = 0; x < WW; x++) {
            int best = 0;
            for (int dy = -r; dy <= r; dy++)
                for (int dx = -r; dx <= r; dx++) {
                    int X = x + dx, Y = y + dy;
                    if (dx * dx + dy * dy > r * r + r || X < 0 || Y < 0 || X >= WW || Y >= WH) continue;
                    if (src[Y * WW + X] > best) best = src[Y * WW + X];
                }
            dst[y * WW + x] = (unsigned char)best;
        }
}
static void make_word(void) {
    static unsigned char flat[WH * WW], e[WH * WW], h[WH * WW];
    /* the word 100 pixels wide (Steam's letters: about 40 of its 256 px high), flat, then turned by 10 degrees (no libm: the sine and
       cosine written out) */
    float em = 30.0f * 100.0f / port_lg_width("TOMBA!", 30.0f);
    port_lg_draw(flat, WW, WH, "TOMBA!", em, (WW - port_lg_width("TOMBA!", em)) / 2, WH / 2 + (int)(em * 0.36f));
    dilate(flat, e, 2);
    dilate(e, h, 3);
    const float co = 0.98481f, si = 0.17365f, cx = WW / 2.0f, cy = WH / 2.0f;
    for (int y = 0; y < WH; y++)
        for (int x = 0; x < WW; x++) {
            /* rising to the right: the source point is the picture point turned back */
            float dx = x - cx, dy = y - cy, sx = co * dx - si * dy + cx, sy = si * dx + co * dy + cy;
            int x0 = (int)(sx + 1) - 1, y0 = (int)(sy + 1) - 1;
            float fx = sx - x0, fy = sy - y0;
            int v[3] = { 0, 0, 0 };
            const unsigned char *src[3] = { flat, e, h };
            for (int k = 0; k < 3; k++) {
                float a = 0;
                for (int j = 0; j < 2; j++)
                    for (int i = 0; i < 2; i++) {
                        int X = x0 + i, Y = y0 + j;
                        if (X < 0 || Y < 0 || X >= WW || Y >= WH) continue;
                        a += src[k][Y * WW + X] * (i ? fx : 1 - fx) * (j ? fy : 1 - fy);
                    }
                v[k] = (int)(a + 0.5f);
            }
            word_a[y * WW + x] = (unsigned char)v[0], word_e[y * WW + x] = (unsigned char)v[1],
            word_h[y * WW + x] = (unsigned char)v[2];
        }
    word_ok = 1;
}
static unsigned char *art_px;   /* the picture being made, RGBA */
static void mix(int x, int y, const unsigned char *c, int a) {
    if (x < 0 || y < 0 || x >= S || y >= S || a <= 0) return;
    unsigned char *p = art_px + ((size_t)y * S + x) * 4;
    if (a > 255) a = 255;
    for (int k = 0; k < 3; k++) p[k] = (unsigned char)(p[k] + (c[k] - p[k]) * a / 255);
}
/* palette: base, hearts, halo, edge, letters (Steam's colours, measured) */
static const unsigned char PINK[5][3] = { {248, 90, 138}, {251, 150, 184}, {252, 168, 198}, {226, 66, 116},
                                          {247, 128, 170} };
static const unsigned char SILVER[5][3] = { {150, 156, 178}, {190, 194, 210}, {196, 200, 216}, {110, 116, 140},
                                            {182, 186, 204} };
static void background(int seed, const unsigned char (*pal)[3]) {
    for (int i = 0; i < S * S; i++)
        art_px[i * 4] = pal[0][0], art_px[i * 4 + 1] = pal[0][1], art_px[i * 4 + 2] = pal[0][2], art_px[i * 4 + 3] = 255;
    /* the hearts: a 7 x 6 outline every 17 pixels, every other row shifted */
    static const char heart[6][8] = { ".##.##.", "#..#..#", "#.....#", ".#...#.", "..#.#..", "...#..." };
    int ox = (seed * 7) % 17, oy = (seed * 5) % 17;
    for (int gy = -1; gy < S / 17 + 2; gy++)
        for (int gx = -1; gx < S / 17 + 2; gx++) {
            int hx = ox + gx * 17 + (gy & 1) * 8, hy = oy + gy * 17;
            for (int y = 0; y < 6; y++)
                for (int x = 0; x < 7; x++)
                    if (heart[y][x] == '#') mix(hx + x, hy + y, pal[1], 120);
        }
    /* the words: a row every 34 pixels, one word every 240 in a row, every other row shifted by half of that */
    if (!word_ok) make_word();
    int bx = -(seed * 37) % 240, by = -(seed * 11) % 34;
    for (int r = -2; r < S / 34 + 3; r++)
        for (int c = -1; c < S / 240 + 2; c++) {
            int wx = bx + c * 240 + (r & 1) * 120 - WW / 2, wy = by + r * 34 - WH / 2 + 17;
            for (int y = 0; y < WH; y++)
                for (int x = 0; x < WW; x++) {
                    int X = wx + x, Y = wy + y;
                    if (X < 0 || Y < 0 || X >= S || Y >= S) continue;
                    mix(X, Y, pal[2], word_h[y * WW + x]);
                    mix(X, Y, pal[3], word_e[y * WW + x]);
                    mix(X, Y, pal[4], word_a[y * WW + x]);
                }
        }
}

/* the sprite at Steam's place: k / 100 pixels of a 256 px icon per sprite pixel, its top left at (x0, y0) of that
   icon (nearest, sampled at the centres of our pixels); first its shape in black (sx, sy) further on, Steam's
   shadow */
static void put_sprite(int k, int x0, int y0, int sx, int sy, int flip) {
    for (int pass = (sx || sy) ? 0 : 1; pass < 2; pass++) {
        int ox = x0 + (pass ? 0 : sx), oy = y0 + (pass ? 0 : sy);
        for (int y = 0; y < S; y++)
            for (int x = 0; x < S; x++) {
                int dx = 2 * x + 1 - ox, dy = 2 * y + 1 - oy;
                if (dx < 0 || dy < 0) continue;
                int u = dx * 100 / k, v = dy * 100 / k;
                if (u >= spw || v >= sph) continue;
                unsigned c = sp[v * SPMAX + (flip ? spw - 1 - u : u)];
                if (!(c >> 24)) continue;
                if (!pass) c = 0xFF000000u;
                unsigned char *p = art_px + ((size_t)y * S + x) * 4;
                p[0] = (unsigned char)c, p[1] = (unsigned char)(c >> 8), p[2] = (unsigned char)(c >> 16), p[3] = 255;
            }
    }
}

static int load_sprite(const Icon *ic) {
    memset(sp, 0, sizeof sp);
    spw = sph = 0;
    switch (ic->src) {
    case SRC_SPR: return spr_frame(ic->n);
    case SRC_WPP: return wpp_frame(ic->n);
    case SRC_EVENT: case SRC_ITEM: case SRC_EXP: case SRC_FRUIT: return pa_frame(ic);
    default: return 0;
    }
}

static unsigned char *art[32];
static signed char art_state[32];   /* 0 not tried, 1 made, -1 not possible */
static unsigned char *volatile steam_art[32];

/* Steam's own picture (steam_win32.c, its thread: GetAchievementIcon, 64 x 64 as Steam hands them out): used instead
   of ours, at S x S (nearest when smaller, the area's average when larger) */
void port_ach_art_steam(const char *id, const unsigned char *rgba, unsigned w, unsigned h) {
    extern int port_ach_index(const char *id);
    int i = port_ach_index(id);
    unsigned char *p;
    if (i < 0 || i >= 32 || !rgba || !w || !h || !(p = malloc(S * S * 4))) return;
    for (int y = 0; y < S; y++)
        for (int x = 0; x < S; x++) {
            unsigned x0 = x * w / S, x1 = (x + 1) * w / S, y0 = y * h / S, y1 = (y + 1) * h / S, n = 0, c[4] = { 0 };
            if (x1 <= x0) x1 = x0 + 1;
            if (y1 <= y0) y1 = y0 + 1;
            for (unsigned v = y0; v < y1; v++)
                for (unsigned u = x0; u < x1; u++, n++)
                    for (int k = 0; k < 4; k++) c[k] += rgba[((size_t)v * w + u) * 4 + k];
            for (int k = 0; k < 4; k++) p[((size_t)y * S + x) * 4 + k] = (unsigned char)(k == 3 ? 255 : c[k] / n);
        }
    steam_art[i] = p;   /* (an older one is left: the game's thread may be drawing it) */
}

const unsigned char *port_ach_art(int i) {
    if (i < 0 || i >= 32) return 0;
    if (steam_art[i]) return steam_art[i];
    if (art_state[i]) return art_state[i] > 0 ? art[i] : 0;
    art_state[i] = -1;
    const Icon *ic = &ICON[i];
    if (ic->src == SRC_NONE || !(art_px = malloc(S * S * 4))) return 0;
    if (ic->src == SRC_PLAT) {
        static const Icon cheer = { SRC_WPP, 188, 0, 0, 0, 0, 0 };   /* Tomba showing his muscles */
        if (!load_sprite(&cheer)) return free(art_px), art_px = 0, (const unsigned char *)0;
        int k = 100 * 208 / (spw > sph ? spw : sph);
        background(i, SILVER);
        put_sprite(k, (256 - spw * k / 100) / 2 - 4, (256 - sph * k / 100) / 2 + 6, 10, 0, 0);
        /* the gold ring */
        for (int y = 0; y < S; y++)
            for (int x = 0; x < S; x++) {
                int d = x < y ? x : y;
                if (S - 1 - x < d) d = S - 1 - x;
                if (S - 1 - y < d) d = S - 1 - y;
                static const unsigned char gold[4][3] = { {60, 40, 10}, {250, 214, 90}, {214, 160, 40}, {120, 80, 20} };
                if (d < 4) mix(x, y, gold[d], 255);
            }
    } else {
        if (!load_sprite(ic)) return free(art_px), art_px = 0, (const unsigned char *)0;
        background(i, PINK);
        put_sprite(ic->k, ic->x, ic->y, ic->sx, ic->sy, ic->flip);
    }
    art[i] = art_px;
    art_px = 0;
    art_state[i] = 1;
    return art[i];
}

/* ---- --ach-icons-dump DIR */
static char dump_dir[512];
int port_ach_icons_dump_set(const char *dir) {
    snprintf(dump_dir, sizeof dump_dir, "%s", dir);
    return 1;
}
void port_ach_icons_tick(void) {
    static int frames;
    if (!dump_dir[0] || ++frames < 30) return;
    for (int i = 0; i < 32; i++) {
        char p[600];
        FILE *f;
        const Icon *ic = ICON[i].src == SRC_PLAT ? 0 : &ICON[i];
        if (ic && load_sprite(ic)) {
            snprintf(p, sizeof p, "%s/spr_%02d.rgba", dump_dir, i + 1);
            if ((f = fopen(p, "wb"))) {
                unsigned char hd[4] = { (unsigned char)spw, 0, (unsigned char)sph, 0 };
                fwrite(hd, 1, 4, f);
                for (int y = 0; y < sph; y++)
                    for (int x = 0; x < spw; x++) {
                        unsigned c = sp[y * SPMAX + x];
                        unsigned char px[4] = { (unsigned char)c, (unsigned char)(c >> 8), (unsigned char)(c >> 16),
                                                (unsigned char)(c >> 24) };
                        fwrite(px, 1, 4, f);
                    }
                fclose(f);
            }
        }
        const unsigned char *a = port_ach_art(i);
        snprintf(p, sizeof p, "%s/art_%02d.rgba", dump_dir, i + 1);
        if (a && (f = fopen(p, "wb"))) {
            fwrite(a, 1, S * S * 4, f);
            fclose(f);
        }
    }
    port_printf("[ach] icons written to %s\n", dump_dir);
    exit(0);
}

/* draws achievement i's picture into the panel canvas (panel_assets) as a side x side square at (x, y), each pixel the
   average of the picture's area under it; grey: in greys and a little darker (not earned yet, as Steam shows them).
   Returns 0 when there is no picture (the caller draws the event icon) */
int port_ach_art_draw(int i, int x, int y, int side, int grey) {
    const unsigned char *a = port_ach_art(i);
    if (!a || side <= 0) return 0;
    for (int Y = 0; Y < side; Y++)
        for (int X = 0; X < side; X++) {
            int x0 = X * S / side, x1 = (X + 1) * S / side, y0 = Y * S / side, y1 = (Y + 1) * S / side;
            unsigned r = 0, g = 0, b = 0, n = 0;
            if (x1 <= x0) x1 = x0 + 1;
            if (y1 <= y0) y1 = y0 + 1;
            for (int v = y0; v < y1; v++)
                for (int u = x0; u < x1; u++) {
                    const unsigned char *p = a + ((size_t)v * S + u) * 4;
                    r += p[0], g += p[1], b += p[2], n++;
                }
            r /= n, g /= n, b /= n;
            if (grey) {
                unsigned l = (r * 77 + g * 150 + b * 29) >> 8;
                r = g = b = l * 3 / 4;
            }
            pa_put(x + X, y + Y, 0xFF000000u | b << 16 | g << 8 | r);
        }
    return 1;
}
