/* --rewilded-logo (port only, experimental, off by default): the port's own logo, "Tombi! Rewilded" ("Tomba! Rewilded"
   on the USA disc), in place of the disc's on the title screen (PRESS START).

   The logo is a drawing of the port: rewilded_logo.inc holds its outlines (tools/rewilded_logo.py), painted here.  The
   title draws its logo from the sprite list TITLE_LOGO_SPRITE_RECS, out of the 8 bpp page at VRAM (256,0) with the
   256 colours at (128,510); port/fixes.txt hands the list to port_rewilded_recs, which puts the new picture on that
   page and gives a list of one sprite, so the bounce, the renderers, --fps and the filters treat it as the game's own.
   With OpenGL at an internal resolution above 1x the sprite samples the same drawing painted at that resolution
   (port_rewilded_rep, a PortTexRep as the texture packs').

   A translation with a title logo of its own (Armenian, Russian: --gfx-loc and the recipe's rect at (256,0)) keeps it.
   The Japanese builds do not call this: their title keeps the disc's logo. */
#include <stdlib.h>
#include <string.h>
#include "../shims/gpu_backend.h"
#if defined(__has_include)
#if __has_include("port_version.h")
#include "port_version.h"
#endif
#endif
#ifndef PORT_VERSION_USA
#define PORT_VERSION_USA 0
#endif
#include "rewilded_logo.inc"
#if PORT_VERSION_USA
#define RL_DATA RL_TOMBA
#define RL_W RL_TOMBA_W
#define RL_H RL_TOMBA_H
#define RL_LAYERS RL_TOMBA_LAYERS
#else
#define RL_DATA RL_TOMBI
#define RL_W RL_TOMBI_W
#define RL_H RL_TOMBI_H
#define RL_LAYERS RL_TOMBI_LAYERS
#endif

extern int port_frame, port_ntsc, port_gfx_loc, port_internal_res;
extern int port_tex_patch_has(int x, int y);
extern int LoadImage(void *, unsigned *);
extern void port_printf(const char *, ...);
extern unsigned port_gl_rep_texture(const unsigned char *rgba, int w, int h);   /* gpu_gl.c */

int port_rewilded_on;                        /* --rewilded-logo */

enum { PAGE_X = 256, CLUT_X = 128, CLUT_Y = 510, SUB = 8 };
typedef struct { short x, y; unsigned char u, v; short w, h, tp, cx, cy; } SprRec;   /* titleDrawSpriteRecs' */

/* Sorts numbers. */
static int cmp_float(const void *a, const void *b) {
    float d = *(const float *)a - *(const float *)b;
    return d < 0 ? -1 : d > 0;
}

/* the drawing at w x h pixels, RGBA with alpha 0 or 255 (the edge is the black outline, hard as the disc logo's) */
static unsigned char *paint(int w, int h) {
    unsigned char *px = calloc((size_t)w * h, 4);
    float *cov = malloc(sizeof(float) * (size_t)(w + 1));
    float *cross = malloc(sizeof(float) * 4096);
    const short *p = RL_DATA;
    const float sx = (float)w / RL_W, sy = (float)h / RL_H;
    if (!px || !cov || !cross) {
        free(px);
        free(cov);
        free(cross);
        return 0;
    }
    for (int layer = 0; layer < RL_LAYERS; layer++) {
        const int rgb[3] = { p[0], p[1], p[2] }, rings = p[3];
        const short *first = p += 4;
        int ymin = 32767, ymax = 0;
        for (int r = 0; r < rings; r++) {
            int n = *p++;
            for (int i = 0; i < n; i++, p += 2) {
                if (p[1] < ymin) ymin = p[1];
                if (p[1] > ymax) ymax = p[1];
            }
        }
        int y0 = (int)(ymin * sy), y1 = (int)(ymax * sy) + 1;
        if (y0 < 0) y0 = 0;
        if (y1 > h) y1 = h;
        for (int y = y0; y < y1; y++) {
            memset(cov, 0, sizeof(float) * (size_t)(w + 1));
            for (int s = 0; s < SUB; s++) {
                const float at = (y + (s + 0.5f) / SUB) / sy;
                const short *q = first;
                int n_cross = 0;
                for (int r = 0; r < rings; r++) {
                    int n = *q++;
                    const short *a = q + 2 * (n - 1), *b = q;
                    for (int i = 0; i < n; i++, a = b, b += 2)
                        if ((a[1] <= at) != (b[1] <= at) && n_cross < 4096)
                            cross[n_cross++] = (a[0] + (at - a[1]) * (b[0] - a[0]) / (b[1] - a[1])) * sx;
                    q += 2 * n;
                }
                qsort(cross, (size_t)n_cross, sizeof *cross, cmp_float);
                for (int i = 0; i + 1 < n_cross; i += 2) {
                    float l = cross[i] < 0 ? 0 : cross[i], e = cross[i + 1] > w ? w : cross[i + 1];
                    if (e <= l) continue;
                    int xl = (int)l, xe = (int)e;
                    if (xl == xe)
                        cov[xl] += e - l;
                    else {
                        cov[xl] += xl + 1 - l;
                        for (int x = xl + 1; x < xe; x++) cov[x] += 1;
                        cov[xe] += e - xe;
                    }
                }
            }
            unsigned char *o = px + (size_t)y * w * 4;
            for (int x = 0; x < w; x++, o += 4) {
                float c = cov[x] / SUB, under = o[3] / 255.0f, all;
                if (c <= 0) continue;
                if (c > 1) c = 1;
                all = c + under * (1 - c);
                for (int k = 0; k < 3; k++) o[k] = (unsigned char)((rgb[k] * c + o[k] * under * (1 - c)) / all + 0.5f);
                o[3] = (unsigned char)(all * 255 + 0.5f);
            }
        }
    }
    free(cov);
    free(cross);
    for (size_t i = 0; i < (size_t)w * h; i++) px[4 * i + 3] = px[4 * i + 3] >= 128 ? 255 : 0;
    return px;
}

/* the size on the screen: as tall as the room over PRESS START allows (its row is 16 higher in the 240-line picture) */
static int tall(void) { return port_ntsc || PORT_VERSION_USA ? 138 : 144; }
/* Width of the logo for its height. */
static int wide(void) { return (tall() * RL_W + RL_H / 2) / RL_H & ~1; }

/* the 8 bpp page and its colours: every 15-bit colour of the picture, or its 255 commonest and the nearest of them */
static int upload(void) {
    typedef struct { short x, y, w, h; } Rect;
    const int w = wide(), h = tall();
    unsigned char *px = paint(w, h), *idx = calloc((size_t)w, (size_t)h);
    unsigned *count = calloc(32768, sizeof *count);
    static unsigned short pal[256];
    int n = 1, ok = px && idx && count;
    if (ok) {
        const size_t size = (size_t)w * h;
        unsigned short *c15 = malloc(size * 2);
        if (!(ok = c15 != 0)) goto out;
        for (size_t i = 0; i < size; i++) {
            const unsigned char *c = px + 4 * i;
            unsigned v = (c[0] * 31u + 127) / 255 | (c[1] * 31u + 127) / 255 << 5 | (c[2] * 31u + 127) / 255 << 10;
            if (!v) v = 0x0421;                                /* (0 is transparent; the disc's black is this one) */
            c15[i] = (unsigned short)(c[3] ? v : 0);
            if (c[3]) count[v]++;
        }
        memset(pal, 0, sizeof pal);
        for (; n < 256; n++) {
            unsigned best = 0;
            for (unsigned v = 1; v < 32768; v++) if (count[v] > count[best]) best = v;
            if (!count[best]) break;
            pal[n] = (unsigned short)best;
            count[best] = 0;
        }
        for (size_t i = 0; i < size; i++) {
            int best = 1, dist = 1 << 30;
            if (!c15[i]) continue;
            for (int k = 1; k < n && dist; k++) {
                int r = (c15[i] & 31) - (pal[k] & 31), g = (c15[i] >> 5 & 31) - (pal[k] >> 5 & 31),
                    b = (c15[i] >> 10 & 31) - (pal[k] >> 10 & 31), d = r * r + g * g + b * b;
                if (d < dist) dist = d, best = k;
            }
            idx[i] = (unsigned char)best;
        }
        free(c15);
        Rect page = { PAGE_X, 0, (short)(w / 2), (short)h }, clut = { CLUT_X, CLUT_Y, 256, 1 };
        LoadImage(&page, (unsigned *)idx);
        LoadImage(&clut, (unsigned *)pal);
    }
out:
    free(px);
    free(idx);
    free(count);
    return ok;
}

static int last_frame = -100, shown;

/* the title's logo sprites, every title frame; the picture goes up when the title appears (the game has just loaded
   its own page then) and when the picture changes between 50 and 60 Hz */
void *port_rewilded_recs(void *disc) {
    static SprRec recs[2];
    static int size;
    const int fresh = port_frame - last_frame > 2;
    if (!port_rewilded_on || (port_gfx_loc && port_tex_patch_has(PAGE_X, 0))) return disc;
    last_frame = port_frame;
    if (fresh || size != tall()) {
        size = tall();
        if (!(shown = upload())) port_printf("[port2] --rewilded-logo: out of memory, the disc's logo stays\n");
    }
    if (!shown) return disc;
    recs[0] = *(const SprRec *)disc;                           /* (its texture page and palette) */
    recs[0].x = (short)((320 - wide()) / 2);
    recs[0].y = PORT_VERSION_USA ? 3 : port_ntsc ? 11 : 12;    /* (the PAL title draws it 8 rows up at 60 Hz) */
    recs[0].u = recs[0].v = 0;
    recs[0].w = (short)wide();
    recs[0].h = (short)size;
    recs[1].x = -1;
    return recs;
}

/* gpu.c, a textured rectangle: the drawing at the internal resolution when this is the logo's sprite, else 0 */
const PortTexRep *port_rewilded_rep(const GpuTex *t, int u, int v, int w, int h) {
    static PortTexRep reps[2];                                 /* (by height: a --fps record may still hold the other) */
    static int scale[2];
    PortTexRep *r = &reps[tall() == 144];
    int *s = &scale[tall() == 144];
    if (!shown || port_frame - last_frame > 2 || port_internal_res <= 1 || port_gpu_be != &port_gpu_gl) return 0;
    if (t->tx != PAGE_X || t->ty || t->depth != 1 || t->cx != CLUT_X || t->cy != CLUT_Y || u || v || w != wide() || h != tall())
        return 0;
    if (*s != port_internal_res) {
        unsigned char *px = paint(w * port_internal_res, h * port_internal_res);
        *s = port_internal_res;
        r->gltex = px ? port_gl_rep_texture(px, w * port_internal_res, h * port_internal_res) : 0;
        r->w = w;
        r->h = h;
        free(px);
    }
    return r->gltex ? r : 0;
}
