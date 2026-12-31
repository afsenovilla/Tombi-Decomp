/* --subtitles (port only): subtitles under the 100 year old man's movie, the one movie of the game with a voice.
 *
 * Tomba! Special Edition (Limited Run Games) plays its own copy of that movie with the subtitles burnt into the
 * picture, in Luckiest Guy, white letters with a black outline (and "Kuma Pigs" in English).  The port plays the
 * disc's movie, so the subtitles here are separate: their own text (movie_subs_text.inc, one list per voice of the
 * disc, the game's own names), the same font (port2/third_party/fonts/luckiest_guy.inc, Apache License 2.0), drawn at
 * the window's resolution over the picture by the presenters (runtime/sdl.c for the software renderer, shims/gpu_gl.c
 * for OpenGL / GL ES), as the --show-fps counter is.  Off unless --subtitles (the launchers' option).
 *
 * shims/psyq.c tells which movie a stream is (port_subs_stream at CdRead2, by the file the stream starts in) and
 * which frame the game took last (port_subs_frame at StGetNext; 15 frames per second); port_st_stop ends it.
 *
 * port_subs_overlay(img_w, img_h, &w, &h, &changed) returns the line(s) to show as RGBA8 (w x h, top row first), sized
 * for a picture img_h pixels high on screen, or NULL when nothing is shown; *changed when the pixels differ from the
 * last call.  The presenter puts it centred at the bottom of the picture (port_subs_margin pixels above its edge). */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* the few math functions the rasterizer needs, here: the 32-bit builds do not link libm (the game's sources declare
   their own; an undefined one becomes a stub that returns 0, gen2.py) */
static double sub_floor(double x) {
    double i = (double)(long long)x;
    return i > x ? i - 1 : i;
}
/* Rounds up, without the maths library. */
static double sub_ceil(double x) {
    double i = (double)(long long)x;
    return i < x ? i + 1 : i;
}
/* Absolute value, without the maths library. */
static double sub_fabs(double x) { return x < 0 ? -x : x; }
/* Square root, without the maths library. */
static double sub_sqrt(double x) {
    if (x <= 0) return 0;
    double r = x > 1 ? x : 1;
    for (int i = 0; i < 60; i++) {
        double n = 0.5 * (r + x / r);
        if (n == r) break;
        r = n;
    }
    return r;
}
/* (only the signed distance field functions use these, and nothing here calls them) */
static double sub_fmod(double x, double y) { return y ? x - y * (double)(long long)(x / y) : 0; }
/* Cosine, without the maths library. */
static double sub_cos(double x) {
    x = sub_fmod(x, 6.283185307179586);
    double t = 1, s = 1;
    for (int i = 1; i < 12; i++) {
        t *= -x * x / ((2 * i - 1) * (2 * i));
        s += t;
    }
    return s;
}
static double sub_acos(double x) {   /* Newton on cos(y) = x */
    double y = 1.5707963267948966 - x;
    for (int i = 0; i < 30; i++) {
        double sn = sub_sqrt(1 - sub_cos(y) * sub_cos(y));
        if (sn < 1e-9) break;
        y += (sub_cos(y) - x) / sn;
    }
    return y;
}
static double sub_pow(double b, double e) {   /* integer exponents (the cubic solver's 1/3 is not used here) */
    double r = 1;
    for (int i = 0; i < (int)e; i++) r *= b;
    return r;
}
#define STBTT_ifloor(x) ((int)sub_floor(x))
#define STBTT_iceil(x) ((int)sub_ceil(x))
#define STBTT_sqrt(x) sub_sqrt(x)
#define STBTT_pow(x, y) sub_pow(x, y)
#define STBTT_fmod(x, y) sub_fmod(x, y)
#define STBTT_cos(x) sub_cos(x)
#define STBTT_acos(x) sub_acos(x)
#define STBTT_fabs(x) sub_fabs(x)
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "../third_party/stb/stb_truetype.h"

#include "../third_party/fonts/luckiest_guy.inc"
#include "../third_party/fonts/noto_armenian_black.inc"

extern void port_printf(const char *fmt, ...);
extern int port_verbose;
extern int port_cd_file_range(const char *path, int *lba, int *sectors);

typedef struct {
    float start, end;                       /* seconds from the movie's first frame */
    const char *text;
} SubCue;
#include "movie_subs_text.inc"

int port_subtitles;                         /* --subtitles: on */

static int sub_movie = -1;                  /* index in SUB_MOVIES of the stream playing, -1: none */
static const SubCue *sub_cues;              /* its cues: the disc's voice, or the dub's (SUB_DUBS) */
static int sub_ncues;
static int sub_frame;                       /* the stream's frame the game took last (1 = the first) */

/* CdRead2: the stream starting at lba; skipped: the movie is not shown */
void port_subs_stream(int lba, int skipped) {
    extern void port_lrgv_stream(int, int);
    port_lrgv_stream(lba, skipped);           /* (--lrg-videos, lrg_video.c) */
    sub_movie = -1;
    sub_frame = 0;
    {
        extern void port_endcard_stream(int, int);
        port_endcard_stream(lba, skipped);
    }
    if (!port_subtitles || skipped) return;
    static int range[sizeof SUB_MOVIES / sizeof SUB_MOVIES[0]][3];   /* looked up, first sector, sectors */
    for (int i = 0; i < (int)(sizeof SUB_MOVIES / sizeof SUB_MOVIES[0]); i++) {
        if (!range[i][0]) {
            range[i][0] = 1;
            if (!port_cd_file_range(SUB_MOVIES[i].iso, &range[i][1], &range[i][2])) range[i][2] = 0;
        }
        if (range[i][2] && lba >= range[i][1] && lba < range[i][1] + range[i][2]) {
            /* a dubbed voice (--movie-audio): its own cues, none when it has no entry */
            extern const char *port_movie_audio_lang(void);
            const char *dub = port_movie_audio_lang();
            sub_cues = SUB_MOVIES[i].cues;
            sub_ncues = SUB_MOVIES[i].n;
            if (dub) {
                sub_cues = 0;
                for (int k = 0; k < (int)(sizeof SUB_DUBS / sizeof SUB_DUBS[0]); k++)
                    if (!strcmp(SUB_DUBS[k].key, dub)) {
                        sub_cues = SUB_DUBS[k].cues;
                        sub_ncues = SUB_DUBS[k].n;
                    }
                if (!sub_cues) {
                    if (port_verbose) port_printf("[port] subtitles: %s plays a dub (%s) without subtitles\n", SUB_MOVIES[i].iso, dub);
                    return;
                }
            }
            sub_movie = i;
            if (port_verbose) port_printf("[port] subtitles: %s%s%s\n", SUB_MOVIES[i].iso, dub ? ", dub " : "", dub ? dub : "");
            return;
        }
    }
}
/* Notes the frame of the movie, for the subtitles. */
void port_subs_frame(int frame) {
    extern void port_lrgv_frame(int);
    port_lrgv_frame(frame);
    sub_frame = frame;
}
/* The movie ends: no more subtitles. */
void port_subs_stream_end(void) {
    extern void port_lrgv_end(void);
    port_lrgv_end();
    sub_movie = -1;
}

/* ---- the text, rasterized */
static stbtt_fontinfo font;
static int font_ok = -1;
/* Luckiest Guy has no Armenian letters: a cue with any is drawn whole in Noto Sans Armenian Black (render) */
static stbtt_fontinfo font_hy;
static int font_hy_ok = -1;
static stbtt_fontinfo *curf = &font;          /* line_width's and render_cue's font */
static float cur_mag = 1;                   /* its size against Luckiest Guy's (all capitals) */
static unsigned char *img;                  /* RGBA */
static int img_w, img_h, img_cap;
static const char *shown;                   /* the cue in img (0: none) */
static int shown_px;                        /* the picture height it was made for */

/* Reads the next letter of a UTF-8 text. */
static int utf8_next(const char **s) {
    const unsigned char *p = (const unsigned char *)*s;
    int c = *p++;
    if (c >= 0xF0 && p[0] && p[1] && p[2]) {
        c = (c & 7) << 18 | (p[0] & 63) << 12 | (p[1] & 63) << 6 | (p[2] & 63);
        p += 3;
    } else if (c >= 0xE0 && p[0] && p[1]) {
        c = (c & 15) << 12 | (p[0] & 63) << 6 | (p[1] & 63);
        p += 2;
    } else if (c >= 0xC0 && p[0]) {
        c = (c & 31) << 6 | (p[0] & 63);
        p += 1;
    }
    *s = (const char *)p;
    return c;
}

/* the width in pixels of a line (up to '\n' or the end) at scale sc */
static float line_width(const char *s, float sc) {
    float w = 0;
    int prev = 0;
    while (*s && *s != '\n') {
        int c = utf8_next(&s), adv, lsb;
        if (prev) w += sc * stbtt_GetCodepointKernAdvance(curf, prev, c);
        stbtt_GetCodepointHMetrics(curf, c, &adv, &lsb);
        w += sc * adv;
        prev = c;
    }
    return w;
}

/* the cue at the picture height px: white letters, a black outline, a soft shadow below right */
static int render_cue(const char *text, int px);
/* Draws a text with the font. */
static int render(const char *text, int px) {
    if (font_ok < 0) font_ok = stbtt_InitFont(&font, font_luckiest_guy, stbtt_GetFontOffsetForIndex(font_luckiest_guy, 0));
    if (!font_ok) return 0;
    curf = &font;
    cur_mag = 1;
    for (const char *q = text; *q;) {
        int c = utf8_next(&q);
        if (c >= 0x530 && c < 0x590) {
            if (font_hy_ok < 0)
                font_hy_ok = stbtt_InitFont(&font_hy, font_noto_armenian_black,
                                            stbtt_GetFontOffsetForIndex(font_noto_armenian_black, 0));
            if (font_hy_ok) curf = &font_hy, cur_mag = 1.2f;   /* mostly x-height letters: 1.2 x reads as big */
            break;
        }
    }
    int r = render_cue(text, px);
    curf = &font;
    cur_mag = 1;
    return r;
}
/* Draws a subtitle, smaller if it is too wide. */
static int render_cue(const char *text, int px) {
    /* as Limited Run's: a line 55 % of the picture's width at most, lines 1/19 of its height apart */
    float size = px / 23.0f * cur_mag;
    if (size < 9) size = 9;
    float sc = stbtt_ScaleForPixelHeight(curf, size);
    int asc, desc, gap;
    stbtt_GetFontVMetrics(curf, &asc, &desc, &gap);
    int line_h = (int)sub_ceil(size * 1.13f),
        ol = (int)(size / 8.0f + 0.5f),               /* the outline's width */
        sh = (int)(size / 14.0f + 0.5f);              /* the shadow's offset */
    if (ol < 1) ol = 1;
    if (sh < 1) sh = 1;
    int nl = 1;
    float maxw = 0;
    for (const char *p = text; *p; p++) if (*p == '\n') nl++;
    for (const char *p = text; p;) {
        float w = line_width(p, sc);
        if (w > maxw) maxw = w;
        p = strchr(p, '\n');
        if (p) p++;
    }
    int pad = ol + sh + 2,
        w = (int)sub_ceil(maxw) + 2 * pad,
        h = nl * line_h + (int)(size * 0.25f) + 2 * pad;
    size_t need = (size_t)w * h;
    unsigned char *cov = calloc(need, 1),            /* the letters' coverage */
                  *out = calloc(need, 1);            /* the outline's (the coverage spread by ol) */
    if (!cov || !out) {
        free(cov);
        free(out);
        return 0;
    }
    int baseline0 = pad + (int)(asc * sc);
    int li = 0;
    for (const char *p = text; p; li++) {
        float x = pad + (maxw - line_width(p, sc)) / 2;
        int base = baseline0 + li * line_h, prev = 0;
        const char *s = p;
        while (*s && *s != '\n') {
            int c = utf8_next(&s), adv, lsb, x0, y0, x1, y1;
            if (prev) x += sc * stbtt_GetCodepointKernAdvance(curf, prev, c);
            stbtt_GetCodepointHMetrics(curf, c, &adv, &lsb);
            float fx = x - (float)sub_floor(x);
            stbtt_GetCodepointBitmapBoxSubpixel(curf, c, sc, sc, fx, 0, &x0, &y0, &x1, &y1);
            int gw = x1 - x0, gh = y1 - y0;
            if (gw > 0 && gh > 0) {
                unsigned char *g = malloc((size_t)gw * gh);
                if (g) {
                    stbtt_MakeCodepointBitmapSubpixel(curf, g, gw, gh, gw, sc, sc, fx, 0, c);
                    int ox = (int)sub_floor(x) + x0, oy = base + y0;
                    for (int yy = 0; yy < gh; yy++)
                        for (int xx = 0; xx < gw; xx++) {
                            int X = ox + xx, Y = oy + yy;
                            if (X < 0 || Y < 0 || X >= w || Y >= h) continue;
                            int v = cov[Y * w + X] + g[yy * gw + xx];
                            cov[Y * w + X] = v > 255 ? 255 : (unsigned char)v;
                        }
                    free(g);
                }
            }
            x += sc * adv;
            prev = c;
        }
        p = strchr(p, '\n');
        if (p) p++;
    }
    /* the outline: the largest coverage within a disc of radius ol (+ a pixel of soft edge) */
    {
        float r = ol + 0.5f;
        int R = ol + 1;
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                int best = 0;
                for (int dy = -R; dy <= R && best < 255; dy++) {
                    int Y = y + dy;
                    if (Y < 0 || Y >= h) continue;
                    for (int dx = -R; dx <= R; dx++) {
                        int X = x + dx;
                        if (X < 0 || X >= w) continue;
                        int v = cov[Y * w + X];
                        if (!v) continue;
                        float d = (float)sub_sqrt((double)(dx * dx + dy * dy)) - r;   /* < 0 inside the disc */
                        if (d >= 1) continue;
                        if (d > 0) v = (int)(v * (1 - d));
                        if (v > best) best = v;
                    }
                }
                out[y * w + x] = (unsigned char)best;
            }
    }
    if (need * 4 > (size_t)img_cap) {
        unsigned char *n = realloc(img, need * 4);
        if (!n) {
            free(cov);
            free(out);
            return 0;
        }
        img = n;
        img_cap = (int)(need * 4);
    }
    /* layers, back to front: the shadow (the outline moved by sh, black at half), the outline (black), the letters */
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int a_sh = 0;
            if (x >= sh && y >= sh) a_sh = out[(y - sh) * w + (x - sh)] / 2;
            int a_ol = out[y * w + x], a_tx = cov[y * w + x];
            /* outline over shadow (both black): alpha only */
            int a = a_ol + a_sh * (255 - a_ol) / 255;
            /* letters (white) over that */
            int A = a_tx + a * (255 - a_tx) / 255;
            int c = A ? a_tx * 255 / A : 0;                         /* white premultiplied by its share */
            unsigned char *o = img + ((size_t)y * w + x) * 4;
            o[0] = o[1] = o[2] = (unsigned char)c;
            o[3] = (unsigned char)A;
        }
    free(cov);
    free(out);
    img_w = w;
    img_h = h;
    return 1;
}

/* Picture of the current subtitle. */
const unsigned char *port_subs_overlay(int pic_w, int pic_h, int *w, int *h, int *changed) {
    (void)pic_w;
    *changed = 0;
    extern int port_lrgv_active(void);
    if (sub_movie < 0 || sub_frame <= 0 || pic_h <= 0 || port_lrgv_active()) {   /* (Limited Run's has its own) */
        shown = 0;
        return 0;
    }
    float t = (sub_frame - 1) / 15.0f;
    const char *cue = 0;
    for (int i = 0; i < sub_ncues; i++)
        if (t >= sub_cues[i].start && t < sub_cues[i].end) cue = sub_cues[i].text;
    if (!cue) {
        shown = 0;
        return 0;
    }
    if (cue != shown || pic_h != shown_px) {
        if (!render(cue, pic_h)) {
            shown = 0;
            return 0;
        }
        shown = cue;
        shown_px = pic_h;
        *changed = 1;
    }
    *w = img_w;
    *h = img_h;
    return img;
}
/* the gap between the subtitles' box and the bottom of the picture */
int port_subs_margin(int pic_h) { return pic_h / 40; }

/* lrg_video.c: a line drawn into an RGB24 picture (W x H) as Limited Run's burnt-in subtitles are: white letters, a
   black outline (em / 16), a hard black shadow drawn out to (em / 7, em / 7) below right; centred on cx, the letters'
   top at row top.  em: the font size in pixels (the em square).  0 = not drawn. */
int port_subs_draw_lrg_line(unsigned char *rgb, int W, int H, const char *text, float em, int cx, int top) {
    if (font_ok < 0) font_ok = stbtt_InitFont(&font, font_luckiest_guy, stbtt_GetFontOffsetForIndex(font_luckiest_guy, 0));
    if (!font_ok) return 0;
    float sc = stbtt_ScaleForMappingEmToPixels(&font, em);
    int ol = (int)(em / 16 + 0.5f), ex = (int)(em / 7 + 0.5f);
    /* the ink box: x from the pen at 0, y from the baseline */
    int ix0 = 1 << 30, ix1 = -(1 << 30), iy0 = 1 << 30, iy1 = -(1 << 30);
    float x = 0;
    int prev = 0;
    for (const char *s = text; *s;) {
        int c = utf8_next(&s), adv, lsb, x0, y0, x1, y1;
        if (prev) x += sc * stbtt_GetCodepointKernAdvance(&font, prev, c);
        stbtt_GetCodepointHMetrics(&font, c, &adv, &lsb);
        stbtt_GetCodepointBitmapBoxSubpixel(&font, c, sc, sc, x - (float)sub_floor(x), 0, &x0, &y0, &x1, &y1);
        if (x1 > x0 && y1 > y0) {
            int ox = (int)sub_floor(x);
            if (ox + x0 < ix0) ix0 = ox + x0;
            if (ox + x1 > ix1) ix1 = ox + x1;
            if (y0 < iy0) iy0 = y0;
            if (y1 > iy1) iy1 = y1;
        }
        x += sc * adv;
        prev = c;
    }
    if (ix1 <= ix0) return 0;
    int pad = ol + ex + 2, w = ix1 - ix0 + 2 * pad, h = iy1 - iy0 + 2 * pad;
    int X0 = cx - (ix1 - ix0) / 2 - pad, Y0 = top - pad;     /* the box's place in the picture */
    unsigned char *cov = calloc((size_t)w * h, 1), *out = calloc((size_t)w * h, 1), *shd = calloc((size_t)w * h, 1);
    if (!cov || !out || !shd) {
        free(cov);
        free(out);
        free(shd);
        return 0;
    }
    x = 0;
    prev = 0;
    for (const char *s = text; *s;) {
        int c = utf8_next(&s), adv, lsb, x0, y0, x1, y1;
        if (prev) x += sc * stbtt_GetCodepointKernAdvance(&font, prev, c);
        stbtt_GetCodepointHMetrics(&font, c, &adv, &lsb);
        float fx = x - (float)sub_floor(x);
        stbtt_GetCodepointBitmapBoxSubpixel(&font, c, sc, sc, fx, 0, &x0, &y0, &x1, &y1);
        int gw = x1 - x0, gh = y1 - y0;
        if (gw > 0 && gh > 0) {
            unsigned char *g = malloc((size_t)gw * gh);
            if (g) {
                stbtt_MakeCodepointBitmapSubpixel(&font, g, gw, gh, gw, sc, sc, fx, 0, c);
                int ox = (int)sub_floor(x) + x0 - ix0 + pad, oy = y0 - iy0 + pad;
                for (int yy = 0; yy < gh; yy++)
                    for (int xx = 0; xx < gw; xx++) {
                        int X = ox + xx, Y = oy + yy;
                        if (X < 0 || Y < 0 || X >= w || Y >= h) continue;
                        int v = cov[Y * w + X] + g[yy * gw + xx];
                        cov[Y * w + X] = v > 255 ? 255 : (unsigned char)v;
                    }
                free(g);
            }
        }
        x += sc * adv;
        prev = c;
    }
    /* the outline: the coverage spread over a disc of radius ol (soft by a pixel) */
    float r = ol + 0.5f;
    for (int y = 0; y < h; y++)
        for (int xx = 0; xx < w; xx++) {
            int best = 0;
            for (int dy = -ol - 1; dy <= ol + 1 && best < 255; dy++) {
                int Y = y + dy;
                if (Y < 0 || Y >= h) continue;
                for (int dx = -ol - 1; dx <= ol + 1; dx++) {
                    int X = xx + dx;
                    if (X < 0 || X >= w) continue;
                    int v = cov[Y * w + X];
                    if (!v) continue;
                    float d = (float)sub_sqrt((double)(dx * dx + dy * dy)) - r;
                    if (d >= 1) continue;
                    if (d > 0) v = (int)(v * (1 - d));
                    if (v > best) best = v;
                }
            }
            out[y * w + xx] = (unsigned char)best;
        }
    /* the shadow: the outline drawn out diagonally, 1..ex pixels */
    for (int y = 0; y < h; y++)
        for (int xx = 0; xx < w; xx++) {
            int best = 0;
            for (int k = 1; k <= ex && best < 255; k++)
                if (y >= k && xx >= k && out[(y - k) * w + xx - k] > best) best = out[(y - k) * w + xx - k];
            shd[y * w + xx] = (unsigned char)best;
        }
    for (int y = 0; y < h; y++) {
        int Y = Y0 + y;
        if (Y < 0 || Y >= H) continue;
        for (int xx = 0; xx < w; xx++) {
            int X = X0 + xx;
            if (X < 0 || X >= W) continue;
            int a = out[y * w + xx] > shd[y * w + xx] ? out[y * w + xx] : shd[y * w + xx], t = cov[y * w + xx];
            unsigned char *p = rgb + ((size_t)Y * W + X) * 3;
            for (int c = 0; c < 3; c++) {
                int v = p[c] * (255 - a) / 255;              /* black outline and shadow */
                p[c] = (unsigned char)(v + (255 - v) * t / 255);   /* white letters */
            }
        }
    }
    free(cov);
    free(out);
    free(shd);
    return 1;
}

/* ---- the font for runtime/ach_toast.c (the achievement pop-up): sizes are the em square in pixels, as Pillow's */
static int lg_font(void) {
    if (font_ok < 0) font_ok = stbtt_InitFont(&font, font_luckiest_guy, stbtt_GetFontOffsetForIndex(font_luckiest_guy, 0));
    return font_ok;
}
/* the ascent above the baseline */
float port_lg_ascent(float em) {
    int asc, desc, gap;
    if (!lg_font()) return 0;
    stbtt_GetFontVMetrics(&font, &asc, &desc, &gap);
    return asc * stbtt_ScaleForMappingEmToPixels(&font, em);
}
/* the advance width of a line of UTF-8 text */
float port_lg_width(const char *text, float em) {
    if (!lg_font()) return 0;
    return line_width(text, stbtt_ScaleForMappingEmToPixels(&font, em));
}
/* 1 when the font has every character of the text */
int port_lg_has_all(const char *text) {
    if (!lg_font()) return 0;
    for (const char *s = text; *s;) {
        int c = utf8_next(&s);
        if (c > ' ' && !stbtt_FindGlyphIndex(&font, c)) return 0;
    }
    return 1;
}
/* adds the letters' coverage of a line to cov (W x H, one byte a pixel): the pen starts at x, the baseline at row base */
void port_lg_draw(unsigned char *cov, int W, int H, const char *text, float em, float x, int base) {
    if (!lg_font()) return;
    float sc = stbtt_ScaleForMappingEmToPixels(&font, em);
    int prev = 0;
    for (const char *s = text; *s && *s != '\n';) {
        int c = utf8_next(&s), adv, lsb, x0, y0, x1, y1;
        if (prev) x += sc * stbtt_GetCodepointKernAdvance(&font, prev, c);
        stbtt_GetCodepointHMetrics(&font, c, &adv, &lsb);
        float fx = x - (float)sub_floor(x);
        stbtt_GetCodepointBitmapBoxSubpixel(&font, c, sc, sc, fx, 0, &x0, &y0, &x1, &y1);
        int gw = x1 - x0, gh = y1 - y0;
        if (gw > 0 && gh > 0) {
            unsigned char *g = malloc((size_t)gw * gh);
            if (g) {
                stbtt_MakeCodepointBitmapSubpixel(&font, g, gw, gh, gw, sc, sc, fx, 0, c);
                int ox = (int)sub_floor(x) + x0, oy = base + y0;
                for (int yy = 0; yy < gh; yy++)
                    for (int xx = 0; xx < gw; xx++) {
                        int X = ox + xx, Y = oy + yy;
                        if (X < 0 || Y < 0 || X >= W || Y >= H) continue;
                        int v = cov[Y * W + X] + g[yy * gw + xx];
                        cov[Y * W + X] = v > 255 ? 255 : (unsigned char)v;
                    }
                free(g);
            }
        }
        x += sc * adv;
        prev = c;
    }
}
/* (ach_toast.c has no libm either) */
double port_lg_sqrt(double x) { return sub_sqrt(x); }

/* ---- the end credits card (port only): one more card after the ending movie's last one ("Developed by: WHOOPEE CAMP
 * Co., Ltd."), drawn as the movie's own credits are: the role in small letters, the name below in bold ones, white on
 * black, at the movie's resolution, blurred as the disc's pictures are, in Comic Neue Bold (a free font close to the
 * credits' own).  The movie's file is not touched: when the ending movie ends on its own (not skipped), StUnSetRing
 * (shims/psyq.c) calls port_endcard_hold, which writes the card into the displayed frame (LoadImage, so every renderer
 * and the widescreen copy get it) and runs the vblanks of a fade in, a hold and a fade out before the game goes on.
 * The sizes and places are those of each movie's last card, measured (END_CARDS). */
#include "../third_party/fonts/comic_neue_bold.inc"

static const char *const ENDCARD_ROLE = "Decompilation & PC / Android port",
                         *const ENDCARD_NAME = "Alberto F. Senovilla";
/* a line's look: caps cap px high, letters xs of their width, bolder by bold px, the caps' top at row top of the
   display area */
typedef struct {
    float cap, xs, bold;
    int top;
} EcLine;
static const struct {
    const char *iso;
    EcLine role, name;
    float centre;                           /* the block's middle column */
} END_CARDS[] = {
    /* PAL (Rev 0 / 1, SCES-01330), display 320 x 256: "Developed by:" columns 92..145 rows 149..160, "WHOOPEE CAMP Co.,
       Ltd." 91..231, 190..201 */
    {"MOVIE/END_EU.STR", {9.0f, 0.70f, 0.25f, 149}, {9.8f, 0.84f, 0.5f, 190}, 161},
    /* USA, display 320 x 224: smaller and lighter, 98..146 x 140..149 and 97..216 x 175..185 */
    {"MOVIE/END_US.STR", {7.6f, 0.76f, 0.125f, 140}, {9.0f, 0.83f, 0.25f, 175}, 157},
};
#define N_END_CARDS ((int)(sizeof END_CARDS / sizeof END_CARDS[0]))
static int endcard_movie = -1;              /* the END_CARDS entry of the stream playing (shown), -1 none */

/* Checks if a movie is one that ends with the port's credits. */
void port_endcard_stream(int lba, int skipped) {
    static int range[N_END_CARDS][3];       /* looked up, first sector, sectors */
    endcard_movie = -1;
    if (skipped) return;
    for (int i = 0; i < N_END_CARDS; i++) {
        if (!range[i][0]) {
            range[i][0] = 1;
            if (!port_cd_file_range(END_CARDS[i].iso, &range[i][1], &range[i][2])) range[i][2] = 0;
        }
        if (range[i][2] && lba >= range[i][1] && lba < range[i][1] + range[i][2]) endcard_movie = i;
    }
}

#define EC_SS 8                             /* supersampling */
static stbtt_fontinfo ec_font;
static int ec_ok = -1;
static float ec_scale(float cap) {          /* font units -> pixels for caps cap px high */
    int x0, y0, x1, y1;
    stbtt_GetCodepointBox(&ec_font, 'H', &x0, &y0, &x1, &y1);
    return cap / (float)(y1 > 0 ? y1 : 1);
}
/* the ink width of a line (pixels) */
static float endcard_width(const char *text, const EcLine *l) {
    float sy = ec_scale(l->cap), sx = sy * l->xs, px = 0, lo = 1e9f, hi = -1e9f;
    int prev = 0;
    for (const char *s = text; *s;) {
        int c = utf8_next(&s), adv, lsb, x0, y0, x1, y1;
        if (prev) px += sx * stbtt_GetCodepointKernAdvance(&ec_font, prev, c);
        stbtt_GetCodepointHMetrics(&ec_font, c, &adv, &lsb);
        if (stbtt_GetCodepointBox(&ec_font, c, &x0, &y0, &x1, &y1)) {
            if (px + x0 * sx < lo) lo = px + x0 * sx;
            if (px + x1 * sx > hi) hi = px + x1 * sx;
        }
        px += sx * adv;
        prev = c;
    }
    return hi > lo ? hi - lo + 2 * l->bold : 0;
}
/* one line's coverage added to cov (W x H): the pen at x */
static void endcard_line(unsigned char *cov, int W, int H, const char *text, const EcLine *l, float x) {
    float sy = ec_scale(l->cap) * EC_SS, sx = sy * l->xs;
    int asc, desc, gap;
    stbtt_GetFontVMetrics(&ec_font, &asc, &desc, &gap);
    /* the band of rows the line can touch: from its caps' top (less the ascenders and the boldness) to its descenders */
    int b0 = l->top - (int)(l->cap * 0.4f) - 2, b1 = l->top + (int)(l->cap * 1.5f) + 3;
    if (b0 < 0) b0 = 0;
    if (b1 > H) b1 = H;
    if (b1 <= b0) return;
    int SW = W * EC_SS, SH = (b1 - b0) * EC_SS;
    unsigned char *big = calloc((size_t)SW * SH, 1), *dil = calloc((size_t)SW * SH, 1);
    if (!big || !dil) {
        free(big);
        free(dil);
        return;
    }
    int hx0, hy0, hx1, hy1;
    stbtt_GetCodepointBox(&ec_font, 'H', &hx0, &hy0, &hx1, &hy1);
    float px = x * EC_SS;
    int base = (int)((l->top - b0) * EC_SS + hy1 * sy + 0.5f), prev = 0, xmin = SW, xmax = 0;
    for (const char *s = text; *s;) {
        int c = utf8_next(&s), adv, lsb, x0, y0, x1, y1;
        if (prev) px += sx * stbtt_GetCodepointKernAdvance(&ec_font, prev, c);
        stbtt_GetCodepointHMetrics(&ec_font, c, &adv, &lsb);
        float fx = px - (float)sub_floor(px);
        stbtt_GetCodepointBitmapBoxSubpixel(&ec_font, c, sx, sy, fx, 0, &x0, &y0, &x1, &y1);
        int gw = x1 - x0, gh = y1 - y0;
        if (gw > 0 && gh > 0) {
            unsigned char *g = malloc((size_t)gw * gh);
            if (g) {
                stbtt_MakeCodepointBitmapSubpixel(&ec_font, g, gw, gh, gw, sx, sy, fx, 0, c);
                int ox = (int)sub_floor(px) + x0, oy = base + y0;
                if (ox < xmin) xmin = ox;
                if (ox + gw > xmax) xmax = ox + gw;
                for (int yy = 0; yy < gh; yy++)
                    for (int xx = 0; xx < gw; xx++) {
                        int X = ox + xx, Y = oy + yy;
                        if (X < 0 || Y < 0 || X >= SW || Y >= SH) continue;
                        int v = big[Y * SW + X] + g[yy * gw + xx];
                        big[Y * SW + X] = v > 255 ? 255 : (unsigned char)v;
                    }
                free(g);
            }
        }
        px += sx * adv;
        prev = c;
    }
    /* bolder: the largest coverage within a disc of radius bold (as a stroke of that width round the letters) */
    float r = l->bold * EC_SS;
    int R = (int)r;
    xmin -= R + 1;
    xmax += R + 1;
    if (xmin < 0) xmin = 0;
    if (xmax > SW) xmax = SW;
    for (int y = 0; y < SH; y++)
        for (int xx = xmin; xx < xmax; xx++) {
            int best = 0;
            for (int dy = -R; dy <= R && best < 255; dy++) {
                int Y = y + dy;
                if (Y < 0 || Y >= SH) continue;
                for (int dx = -R; dx <= R; dx++) {
                    int X = xx + dx;
                    if (X < 0 || X >= SW || dx * dx + dy * dy > r * r) continue;
                    if (big[Y * SW + X] > best) best = big[Y * SW + X];
                }
            }
            dil[y * SW + xx] = (unsigned char)best;
        }
    for (int y = b0; y < b1; y++)
        for (int xx = xmin / EC_SS; xx < W && xx * EC_SS < xmax; xx++) {
            int sum = 0;
            for (int j = 0; j < EC_SS; j++)
                for (int i = 0; i < EC_SS; i++) {
                    int X = xx * EC_SS + i;
                    if (X < SW) sum += dil[((y - b0) * EC_SS + j) * SW + X];
                }
            int v = cov[y * W + xx] + sum / (EC_SS * EC_SS);
            cov[y * W + xx] = v > 255 ? 255 : (unsigned char)v;
        }
    free(big);
    free(dil);
}

/* StUnSetRing: the ending movie ended on its own (skipped: the game's MOVIE_SKIP_REQUEST): the card */
void port_endcard_hold(int skipped) {
    int m = endcard_movie;
    endcard_movie = -1;
    if (m < 0 || skipped) return;
    if (ec_ok < 0) ec_ok = stbtt_InitFont(&ec_font, font_comic_neue_bold, stbtt_GetFontOffsetForIndex(font_comic_neue_bold, 0));
    if (!ec_ok) return;
    extern void port_gpu_disp(int *, int *, int *, int *, int *);
    extern int LoadImage(void *, unsigned int *);
    extern void port_vblank(void);
    extern int port_vblank_nested;
    extern int port_hz;
    int dx, dy, W, H, rgb24;
    port_gpu_disp(&dx, &dy, &W, &H, &rgb24);
    if (W != 320 || H < 200 || H > 256) return;              /* (the movies' display: 320 x 224 / 256) */
    const EcLine *role = &END_CARDS[m].role, *name = &END_CARDS[m].name;
    unsigned char *cov = calloc((size_t)W * H, 1), *tmp = calloc((size_t)W * H, 1);
    int words = rgb24 ? W * 3 / 2 : W;                       /* (24-bit: 1.5 VRAM columns a pixel) */
    unsigned short *img = calloc((size_t)words * H, 2);
    if (!cov || !tmp || !img) {
        free(cov);
        free(tmp);
        free(img);
        return;
    }
    float wr = endcard_width(ENDCARD_ROLE, role), wn = endcard_width(ENDCARD_NAME, name), bw = wr > wn ? wr : wn,
          x = END_CARDS[m].centre - bw / 2;
    endcard_line(cov, W, H, ENDCARD_ROLE, role, x + role->bold);
    endcard_line(cov, W, H, ENDCARD_NAME, name, x + name->bold);
    /* the disc pictures' softness: a gaussian of sigma 0.45 (taps 0.072, 0.856, 0.072), across then down */
    for (int pass = 0; pass < 2; pass++) {
        for (int y = 0; y < H; y++)
            for (int xx = 0; xx < W; xx++) {
                int a = pass ? (y > 0 ? cov[(y - 1) * W + xx] : 0) : (xx > 0 ? cov[y * W + xx - 1] : 0),
                    b = cov[y * W + xx],
                    c = pass ? (y + 1 < H ? cov[(y + 1) * W + xx] : 0) : (xx + 1 < W ? cov[y * W + xx + 1] : 0);
                tmp[y * W + xx] = (unsigned char)((72 * a + 856 * b + 72 * c + 500) / 1000);
            }
        memcpy(cov, tmp, (size_t)W * H);
    }
    /* a quarter second of black, 0.6 s fading in, 3.6 s shown, 0.6 s fading out, a quarter second of black */
    const int black = port_hz / 4, fade = port_hz * 6 / 10, hold = port_hz * 36 / 10;
    const int total = black + fade + hold + fade + black;
    int last = -1;
    for (int t = 0; t < total; t++) {
        int k = t - black;
        int lv = k < 0 ? 0 : k < fade ? k * 256 / fade : k < fade + hold ? 256
               : k < 2 * fade + hold ? (2 * fade + hold - k) * 256 / fade : 0;   /* 0..256 */
        if (lv != last) {
            last = lv;
            memset(img, 0, (size_t)words * H * 2);
            for (int y = 0; y < H; y++)
                for (int xx = 0; xx < W; xx++) {
                    int v = cov[y * W + xx] * lv >> 8;
                    if (!v) continue;
                    if (rgb24) {
                        unsigned char *b = (unsigned char *)img + (size_t)y * words * 2 + xx * 3;
                        b[0] = b[1] = b[2] = (unsigned char)v;
                    } else {
                        int g = v >> 3;
                        img[(size_t)y * words + xx] = (unsigned short)(g | g << 5 | g << 10);
                    }
                }
            struct { short x, y, w, h; } r = {(short)dx, (short)dy, (short)words, (short)H};
            LoadImage(&r, (unsigned int *)img);
        }
        port_vblank_nested++;
        port_vblank();
        port_vblank_nested--;
    }
    free(cov);
    free(tmp);
    free(img);
    if (port_verbose) port_printf("[port] end credits card shown (%d vblanks)\n", total);
}
