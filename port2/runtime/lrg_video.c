/* --lrg-videos DIR (port only): the HD movies of Tomba! Special Edition (Limited Run Games, Steam) in place of the
 * disc's.
 *
 * Limited Run's assets/videos holds the game's movies re-encoded at 1920x1080 / 30 fps (Theora in Ogg): the disc's
 * picture (all of its 320x224, not cropped) stretched over the full height, pillarboxed, in columns LRG_X0..LRG_X1.
 * The game still plays the disc's stream (its timing, the XA sound and the end of the movie stay the game's); this
 * file only swaps the picture shown: gpu.c's 24-bit present asks port_lrgv_present for a substitute of the frame,
 * the same display area at 1080/224 times the size, the HD picture on the movie's 224 rows and black elsewhere (so no
 * leftover of the last game frame above and below the movie).  The HD frame is the one at the movie's time: the
 * disc frame the game took last (15 per second, movie_subs.c tracks it) plus the vblanks since.
 *
 * Which disc movie is which file: LRG_MOVIES.  Left on the disc's: the ending (LRG's has the Japanese credits),
 * LOGO, BUNMEI, and the 100 year old man in Dutch, Swedish and Danish (no LRG version).
 *
 * The English 100 year old man movie burns in "...stolen by the KUMA PIGS", a name no text of the game uses: in its
 * frames with that line (LRG_FIXES) both lines are taken out (the hole filled from the picture round it) and drawn again with "Koma", in the same font, size and place (movie_subs.c
 * port_subs_draw_lrg_line).  Nothing is written to Limited Run's files.
 *
 * Decoding: libtheora + libogg (third_party/theora, third_party/ogg; BSD), video only. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ogg/ogg.h>
#include <theora/theoradec.h>

extern void port_printf(const char *fmt, ...);
extern int port_verbose;
extern int port_frame;
extern int port_hz;
extern int port_cd_file_range(const char *path, int *lba, int *sectors);
extern int port_subs_draw_lrg_line(unsigned char *rgb, int W, int H, const char *text, float em, int cx, int top);

const char *port_lrg_videos;                /* --lrg-videos: Limited Run's assets/videos folder */
const char *port_lrg_fixed;                 /* --lrg-fixed: copies made by --fix-lrg-video (played instead, as they are) */
int port_lrg_no_fix;                        /* --lrg-no-fix: no fix at run time (Steam: the patcher's copy or nothing) */

#define LRG_W 1920
#define LRG_H 1080
#define LRG_X0 180                          /* the picture's columns in LRG's frames */
#define LRG_X1 1738

static const struct {
    const char *iso, *ogv;
} LRG_MOVIES[] = {
    {"MOVIE/OP_INST.STR", "tomba_intro.ogv"},
    {"MOVIE/100_B.STR", "new_100_us.ogv"}, {"MOVIE/100US.STR", "new_100_us.ogv"},
    {"MOVIE/100_F.STR", "new_100_fr.ogv"}, {"MOVIE/100_G.STR", "new_100_de.ogv"},
    {"MOVIE/100_I.STR", "new_100_it.ogv"}, {"MOVIE/100_S.STR", "new_100_sp.ogv"},
    {"MOVIE/100_P.STR", "new_100_pt.ogv"},
    {"MOVIE/ARASHI.STR", "new_arashi.ogv"}, {"MOVIE/BAKKASU.STR", "new_bakkasu.ogv"},
    {"MOVIE/BOY.STR", "new_boy.ogv"}, {"MOVIE/BUNMEI2.STR", "new_bunmel2.ogv"},
    {"MOVIE/HANA.STR", "new_hana.ogv"}, {"MOVIE/HONOO2.STR", "new_honoo2.ogv"},
    {"MOVIE/JUNGLE.STR", "new_jungle.ogv"}, {"MOVIE/KARAKURI.STR", "new_karakuri.ogv"},
    {"MOVIE/MABUTA.STR", "new_mabuta.ogv"}, {"MOVIE/MANTION.STR", "new_mantion.ogv"},
    {"MOVIE/MCC.STR", "new_mcc.ogv"}, {"MOVIE/MILLION.STR", "new_million.ogv"},
    {"MOVIE/MIST.STR", "new_mist.ogv"}, {"MOVIE/NOZOITE1.STR", "new_nozoite1.ogv"},
    {"MOVIE/NOZOITE2.STR", "new_nozoite2.ogv"}, {"MOVIE/SORA1.STR", "new_sora01.ogv"},
    {"MOVIE/SORA2.STR", "new_sora02.ogv"},
};
#define N_MOVIES ((int)(sizeof LRG_MOVIES / sizeof LRG_MOVIES[0]))

/* the frames of a file whose burnt-in lines are drawn again (first..last, 0-based at 30 fps): the lines' ink tops in
   LRG's frame, the font size (em, pixels) as LRG's */
static const struct {
    const char *ogv;
    int first, last;
    float em;
    const char *line[2];
    int top[2];
} LRG_FIXES[] = {
    {"new_100_us.ogv", 493, 578, 48, {"I bet your Grandpa's bracelet", "that was stolen by the Koma Pigs"}, {930, 991}},
};

/* ---- the stream */
static int cur = -1;                        /* LRG_MOVIES index playing, -1 none */
static int disc_frame, disc_vb;             /* the disc frame the game took last, port_frame then */
static FILE *fp;
static ogg_sync_state oy;
static ogg_stream_state to;
static th_info ti;
static th_comment tc;
static th_setup_info *ts;
static th_dec_ctx *td;
static int have_stream, decoded = -1;       /* index of the frame in yuv (-1 none) */
static th_ycbcr_buffer yuv;
static int dead;                            /* the file failed: the disc's picture */
static unsigned char *hd;                   /* the substitute frame, RGB24 */
static int hd_w, hd_h, hd_frame = -2, hd_src_w, hd_src_h;
static int pic_w, pic_x;                   /* the HD picture's width and first column in hd (a wide frame: centred) */
static int fix_i = -1;                      /* LRG_FIXES of this file, -1 none */

static void fix_free(void);
/* Closes the video. */
static void close_file(void) {
    if (td) th_decode_free(td);
    td = 0;
    if (ts) th_setup_free(ts);
    ts = 0;
    if (have_stream) ogg_stream_clear(&to);
    have_stream = 0;
    if (fp) {
        ogg_sync_clear(&oy);
        th_info_clear(&ti);
        th_comment_clear(&tc);
        fclose(fp);
    }
    fp = 0;
    decoded = -1;
    hd_frame = -2;
    fix_free();
}

/* Reads the next page of the video file. */
static int read_page(ogg_page *og) {
    while (ogg_sync_pageout(&oy, og) != 1) {
        char *b = ogg_sync_buffer(&oy, 65536);
        size_t n = fread(b, 1, 65536, fp);
        if (!n) return 0;
        ogg_sync_wrote(&oy, (long)n);
    }
    return 1;
}

/* Opens one of LRG's videos. "fixed" tells if it is the repaired copy. */
static int open_file(const char *name, int *fixed) {
    char path[1024];
    *fixed = 0;
    if (port_lrg_fixed) {
        snprintf(path, sizeof path, "%s/%s", port_lrg_fixed, name);
        if ((fp = fopen(path, "rb"))) *fixed = 1;
    }
    if (!fp) {
        snprintf(path, sizeof path, "%s/%s", port_lrg_videos, name);
        fp = fopen(path, "rb");
    }
    if (!fp) return 0;
    ogg_sync_init(&oy);
    th_info_init(&ti);
    th_comment_init(&tc);
    ogg_page og;
    ogg_packet op;
    /* the headers: the Theora stream's three packets (other streams, Vorbis, are skipped) */
    while (!td && read_page(&og)) {
        if (ogg_page_bos(&og) && !have_stream) {
            ogg_stream_init(&to, ogg_page_serialno(&og));
            ogg_stream_pagein(&to, &og);
            if (ogg_stream_packetpeek(&to, &op) == 1 && th_decode_headerin(&ti, &tc, &ts, &op) >= 0) {
                ogg_stream_packetout(&to, &op);
                have_stream = 1;
            } else
                ogg_stream_clear(&to);
            continue;
        }
        if (!have_stream || ogg_page_serialno(&og) != to.serialno) continue;
        ogg_stream_pagein(&to, &og);
        while (!td && ogg_stream_packetpeek(&to, &op) == 1) {
            int r = th_decode_headerin(&ti, &tc, &ts, &op);
            if (r < 0) return 0;
            if (r == 0) {
                td = th_decode_alloc(&ti, ts);       /* (op, the first frame's packet, stays queued) */
                break;
            }
            ogg_stream_packetout(&to, &op);
        }
    }
    if (!td || ti.pic_width != LRG_W || ti.pic_height != LRG_H || ti.pixel_fmt != TH_PF_420) return 0;
    return 1;
}

/* decode up to frame k (0-based); 0 = the file ended first */
static int decode_to(int k) {
    ogg_packet op;
    ogg_page og;
    while (decoded < k) {
        if (ogg_stream_packetout(&to, &op) == 1) {
            if (th_decode_packetin(td, &op, 0) < 0) continue;      /* (a bad packet) */
            decoded++;                           /* (TH_DUPFRAME: the previous picture again) */
            if (decoded >= k) th_decode_ycbcr_out(td, yuv);
            continue;
        }
        if (!read_page(&og)) return 0;
        if (ogg_page_serialno(&og) == to.serialno) ogg_stream_pagein(&to, &og);
    }
    return 1;
}

/* movie_subs.c: a stream starts (lba: its first sector; skipped: the game does not show it) / a frame / the end */
void port_lrgv_stream(int lba, int skipped) {
    close_file();
    cur = -1;
    fix_i = -1;
    disc_frame = 0;
    if (!port_lrg_videos || skipped) return;
    static int range[N_MOVIES][3];
    for (int i = 0; i < N_MOVIES; i++) {
        if (!range[i][0]) {
            range[i][0] = 1;
            if (!port_cd_file_range(LRG_MOVIES[i].iso, &range[i][1], &range[i][2])) range[i][2] = 0;
        }
        if (range[i][2] && lba >= range[i][1] && lba < range[i][1] + range[i][2]) {
            int fixed;
            if (!open_file(LRG_MOVIES[i].ogv, &fixed)) {
                port_printf("[port] lrg-videos: %s not usable, the disc's %s plays\n", LRG_MOVIES[i].ogv, LRG_MOVIES[i].iso);
                close_file();
                return;
            }
            cur = i;
            dead = 0;
            for (int f = 0; f < (int)(sizeof LRG_FIXES / sizeof LRG_FIXES[0]) && !fixed && !port_lrg_no_fix; f++)
                if (!strcmp(LRG_FIXES[f].ogv, LRG_MOVIES[i].ogv)) fix_i = f;
            if (port_verbose) port_printf("[port] lrg-videos: %s plays %s%s\n", LRG_MOVIES[i].iso, LRG_MOVIES[i].ogv,
                                          fixed ? " (the fixed copy)" : "");
            return;
        }
    }
}
/* Shows LRG's frame that goes with a frame of the disc's movie. */
void port_lrgv_frame(int frame) {
    if (frame != disc_frame) {
        disc_frame = frame;
        disc_vb = port_frame;
    }
}
/* Closes the video at the end of the movie. */
void port_lrgv_end(void) {
    close_file();
    cur = -1;
}
/* the movie playing shows Limited Run's picture (with its own burnt-in subtitles, for the 100 year old man) */
int port_lrgv_active(void) { return cur >= 0 && !dead; }

/* ---- the picture */
static unsigned char clamp8(int v) { return v < 0 ? 0 : v > 255 ? 255 : (unsigned char)v; }

/* the decoded frame's picture columns into rows y0.. of hd (hd_w wide, nearest column) */
static void yuv_to_hd(int y0) {
    int pw = LRG_X1 - LRG_X0;
    static int *xs, xs_w;
    if (xs_w != pic_w) {
        free(xs);
        xs = malloc(sizeof(int) * pic_w);
        if (!xs) {
            xs_w = 0;
            return;
        }
        for (int x = 0; x < pic_w; x++) xs[x] = LRG_X0 + (int)((x + 0.5) * pw / pic_w);
        xs_w = pic_w;
    }
    int ox = ti.pic_x, oy = ti.pic_y;
    for (int y = 0; y < LRG_H; y++) {
        const unsigned char *Y = yuv[0].data + (size_t)(y + oy) * yuv[0].stride + ox,
                            *U = yuv[1].data + (size_t)((y + oy) >> 1) * yuv[1].stride + (ox >> 1),
                            *V = yuv[2].data + (size_t)((y + oy) >> 1) * yuv[2].stride + (ox >> 1);
        unsigned char *o = hd + ((size_t)(y0 + y) * hd_w + pic_x) * 3;
        for (int x = 0; x < pic_w; x++, o += 3) {
            int sx = xs[x];
            int c = (Y[sx] - 16) * 298, d = U[sx >> 1] - 128, e = V[sx >> 1] - 128;
            o[0] = clamp8((c + 409 * e + 128) >> 8);
            o[1] = clamp8((c - 100 * d - 208 * e + 128) >> 8);
            o[2] = clamp8((c + 516 * d + 128) >> 8);
        }
    }
}

/* box maximum / mean over radius r, separable, on a w x h byte plane */
static void box(unsigned char *p, int w, int h, int r, int maxf) {
    unsigned char *t = malloc((size_t)w * h);
    if (!t) return;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int a = x - r < 0 ? 0 : x - r, b = x + r >= w ? w - 1 : x + r, m = 0, s = 0;
            for (int k = a; k <= b; k++) {
                int v = p[y * w + k];
                if (v > m) m = v;
                s += v;
            }
            t[y * w + x] = maxf ? (unsigned char)m : (unsigned char)(s / (b - a + 1));
        }
    for (int x = 0; x < w; x++)
        for (int y = 0; y < h; y++) {
            int a = y - r < 0 ? 0 : y - r, b = y + r >= h ? h - 1 : y + r, m = 0, s = 0;
            for (int k = a; k <= b; k++) {
                int v = t[k * w + x];
                if (v > m) m = v;
                s += v;
            }
            p[y * w + x] = maxf ? (unsigned char)m : (unsigned char)(s / (b - a + 1));
        }
    free(t);
}

/* LRG_FIXES: the old lines out of rows [y0 + 900, y0 + 1060) of hd, filled from the picture round them, then the new
   lines.  The lines stand still, so what depends on them only (the hole, the pixels round it the fill is taken from,
   the new lines as an alpha layer) is made once, on the first frame with them; each frame then only fills the hole: a
   normalised blur of the pixels round it on a grid of 4x4 blocks (the background there is smooth), sampled bilinearly
   (about 80 ms a frame at full size on the PC build, too slow for 30 frames a second) */
enum { FX_R0 = 900, FX_R1 = 1060, FX_G = 4, FX_GR = 8 };
static unsigned char *fx_m, *fx_ring, *fx_a, *fx_c;  /* hole (soft), pixels to fill from, new lines: alpha, colour */
static int fx_key[4] = {-1, -1, -1, -1};             /* fix_i, pic_w, pic_x, hd_w they were made for */
static float *fx_g, *fx_t;

/* Frees the memory of the repair. */
static void fix_free(void) {
    free(fx_m), free(fx_ring), free(fx_a), free(fx_c), free(fx_g), free(fx_t);
    fx_m = fx_ring = fx_a = fx_c = 0;
    fx_g = fx_t = 0;
    fx_key[0] = -1;
}

#define PX(i) (hd + ((size_t)(y0 + FX_R0 + (i) / w) * hd_w + pic_x + (i) % w) * 3)
/* Finds the damaged part of a frame. */
static int fix_prepare(int y0) {
    int h = FX_R1 - FX_R0, w = pic_w, gw = (w + FX_G - 1) / FX_G, gh = (h + FX_G - 1) / FX_G;
    if (fx_m && fx_key[0] == fix_i && fx_key[1] == pic_w && fx_key[2] == pic_x && fx_key[3] == hd_w) return 1;
    fix_free();
    fx_m = calloc((size_t)w * h, 1), fx_ring = calloc((size_t)w * h, 1);
    fx_a = calloc((size_t)w * h, 1), fx_c = calloc((size_t)w * h, 3);
    fx_g = malloc(sizeof(float) * gw * gh * 4), fx_t = malloc(sizeof(float) * gw * gh * 4);
    unsigned char *b0 = malloc((size_t)hd_w * LRG_H * 3), *b1 = malloc((size_t)hd_w * LRG_H * 3);
    unsigned char *near = malloc((size_t)w * h);
    if (!fx_m || !fx_ring || !fx_a || !fx_c || !fx_g || !fx_t || !b0 || !b1 || !near) {
        free(b0), free(b1), free(near);
        fix_free();
        return 0;
    }
    unsigned char *m = fx_m, *ring = fx_ring;
    for (int i = 0; i < w * h; i++) {
        const unsigned char *p = PX(i);
        m[i] = p[0] > 225 && p[1] > 225 && p[2] > 225 ? 255 : 0;
    }
    /* the letters with their outline (a few pixels round) and their shadow (drawn out 8 pixels below right) */
    box(m, w, h, 8, 1);
    for (int y = h - 1; y >= 0; y--)
        for (int x = w - 1; x >= 0; x--)
            for (int k = 1; k <= 8 && !m[y * w + x]; k++)
                if (y >= k && x >= k && m[(y - k) * w + x - k]) m[y * w + x] = 255;
    memcpy(ring, m, (size_t)w * h);
    box(ring, w, h, 12, 1);
    memcpy(near, m, (size_t)w * h);            /* pixels next to the hole: LRG's soft shadow still darkens them */
    box(near, w, h, 3, 1);
    for (int i = 0; i < w * h; i++)
        if (near[i]) ring[i] = 0;
    free(near);
    box(m, w, h, 2, 0);                       /* a soft edge */
    /* the new lines drawn once on black and once on white: alpha and colour (the frame's x: LRG's minus LRG_X0) */
    memset(b0, 0, (size_t)hd_w * LRG_H * 3);
    memset(b1, 255, (size_t)hd_w * LRG_H * 3);
    for (int l = 0; l < 2; l++)
        if (LRG_FIXES[fix_i].line[l])
            for (int k = 0; k < 2; k++)
                port_subs_draw_lrg_line(k ? b1 : b0, hd_w, LRG_H, LRG_FIXES[fix_i].line[l],
                                        LRG_FIXES[fix_i].em * w / (LRG_X1 - LRG_X0),
                                        pic_x + (int)((LRG_W / 2 - LRG_X0) * (float)w / (LRG_X1 - LRG_X0)),
                                        LRG_FIXES[fix_i].top[l]);
    for (int i = 0; i < w * h; i++) {
        size_t o = ((size_t)(FX_R0 + i / w) * hd_w + pic_x + i % w) * 3;
        int a = 0;
        for (int c = 0; c < 3; c++)
            if (255 - (b1[o + c] - b0[o + c]) > a) a = 255 - (b1[o + c] - b0[o + c]);
        fx_a[i] = (unsigned char)a;
        for (int c = 0; c < 3; c++) fx_c[(size_t)i * 3 + c] = a ? clamp8(b0[o + c] * 255 / a) : 0;
    }
    free(b0), free(b1);
    fx_key[0] = fix_i, fx_key[1] = pic_w, fx_key[2] = pic_x, fx_key[3] = hd_w;
    return 1;
}

/* Finds the damaged lines of a frame. */
static void fix_lines(int y0) {
    int h = FX_R1 - FX_R0, w = pic_w, gw = (w + FX_G - 1) / FX_G, gh = (h + FX_G - 1) / FX_G, r = FX_GR;
    if (!fix_prepare(y0)) return;
    float *g = fx_g, *t = fx_t;
    memset(g, 0, sizeof(float) * gw * gh * 4);
    for (int i = 0; i < w * h; i++)
        if (fx_ring[i]) {
            const unsigned char *p = PX(i);
            float *q = g + ((size_t)(i / w / FX_G) * gw + i % w / FX_G) * 4;
            q[0] += p[0], q[1] += p[1], q[2] += p[2], q[3] += 1;
        }
    for (int pass = 0; pass < 3; pass++) {
        for (int y = 0; y < gh; y++) { /* rows */
            float acc[4] = {0, 0, 0, 0};
            for (int x = -r; x < gw + r; x++) {
                int xa = x + r, xr = x - r - 1;
                if (xa < gw)
                    for (int c = 0; c < 4; c++) acc[c] += g[(y * gw + xa) * 4 + c];
                if (xr >= 0)
                    for (int c = 0; c < 4; c++) acc[c] -= g[(y * gw + xr) * 4 + c];
                if (x >= 0 && x < gw)
                    for (int c = 0; c < 4; c++) t[(y * gw + x) * 4 + c] = acc[c];
            }
        }
        for (int x = 0; x < gw; x++) { /* columns */
            float acc[4] = {0, 0, 0, 0};
            for (int y = -r; y < gh + r; y++) {
                int ya = y + r, yr = y - r - 1;
                if (ya < gh)
                    for (int c = 0; c < 4; c++) acc[c] += t[(ya * gw + x) * 4 + c];
                if (yr >= 0)
                    for (int c = 0; c < 4; c++) acc[c] -= t[(yr * gw + x) * 4 + c];
                if (y >= 0 && y < gh)
                    for (int c = 0; c < 4; c++) g[(y * gw + x) * 4 + c] = acc[c];
            }
        }
    }
    for (int i = 0; i < gw * gh; i++) {       /* the blurred colours themselves (sums over weights) */
        float s = g[i * 4 + 3];
        for (int c = 0; c < 3; c++) g[i * 4 + c] = s > 1e-3f ? g[i * 4 + c] / s : 0;
    }
    for (int i = 0; i < w * h; i++) {
        int mi = fx_m[i], ai = fx_a[i];
        if (!mi && !ai) continue;
        unsigned char *p = PX(i);
        if (mi) {
            float sx = (i % w + 0.5f) / FX_G - 0.5f, sy = (i / w + 0.5f) / FX_G - 0.5f;
            int ix = (int)sx, iy = (int)sy;
            if (sx < 0) sx = 0, ix = 0;
            if (sy < 0) sy = 0, iy = 0;
            if (ix > gw - 2) ix = gw - 2, sx = (float)ix + 1;
            if (iy > gh - 2) iy = gh - 2, sy = (float)iy + 1;
            float fx = sx - ix, fy = sy - iy;
            const float *a = g + ((size_t)iy * gw + ix) * 4, *b = a + (size_t)gw * 4;
            for (int c = 0; c < 3; c++) {
                float v = (a[c] * (1 - fx) + a[c + 4] * fx) * (1 - fy) + (b[c] * (1 - fx) + b[c + 4] * fx) * fy;
                p[c] = clamp8((p[c] * (255 - mi) + (int)(v + 0.5f) * mi) / 255);
            }
        }
        if (ai)
            for (int c = 0; c < 3; c++) p[c] = (unsigned char)((p[c] * (255 - ai) + fx_c[(size_t)i * 3 + c] * ai) / 255);
    }
}
#undef PX

/* gpu.c, the 24-bit present: the substitute of the disc frame rgb (w x h), or 0 for the disc's own */
const unsigned char *port_lrgv_present(const unsigned char *rgb, int w, int h, int *ow, int *oh) {
    if (cur < 0 || dead || disc_frame <= 0 || w <= 0 || h < 224) return 0;
    /* the movie's time: the disc frame taken last, plus the vblanks since (at most one disc frame's time) */
    int hz = port_hz > 0 ? port_hz : 50;
    int vb = port_frame - disc_vb;
    if (vb < 0) vb = 0;
    if (vb * 15 > hz) vb = hz / 15;
    int k = (int)(((disc_frame - 1) / 15.0 + (double)vb / hz) * ti.fps_numerator / (ti.fps_denominator ? ti.fps_denominator : 1));
    if (k < decoded) k = decoded;              /* (never back) */
    if (decoded < 0 || k > decoded) {
        if (!decode_to(k)) {
            if (decoded < 0) {
                port_printf("[port] lrg-videos: no picture in the file\n");
                dead = 1;
                return 0;
            }
            k = decoded;                        /* (the file is shorter: its last frame stays) */
        }
    }
    /* the frame is shown 4:3 (sdl.c port_window_fit): nh * 4 / 3 wide keeps LRG's picture (1558 x 1080, the 224
       lines in 240 of a 4:3 NTSC screen) in its own shape, with bands at its sides; the disc frame's width scaled
       (PAL: 224 of 256 lines) stretched it 5.5 % wider than LRG shows it */
    int pw = LRG_X1 - LRG_X0, nh = (int)((long)h * LRG_H / 224), nw = (nh * 4 / 3 + 1) & ~1;
    if (nw < pw) {                             /* (an NTSC frame, 224 or 240 lines: the picture's width sets the size) */
        nw = pw;
        nh = (pw * 3 / 4 + 1) & ~1;
    }
    if (!hd || hd_w != nw || hd_h != nh || hd_src_w != w || hd_src_h != h) {
        free(hd);
        hd = malloc((size_t)nw * nh * 3);
        if (!hd) {
            dead = 1;
            return 0;
        }
        hd_w = nw;
        hd_h = nh;
        hd_src_w = w;
        hd_src_h = h;
        pic_w = pw;
        pic_x = (nw - pw) / 2;
        memset(hd, 0, (size_t)nw * nh * 3);     /* the rows above and below the movie: black */
        hd_frame = -2;
    }
    int y0 = (nh - LRG_H) / 2;
    if (hd_frame != decoded) {
        yuv_to_hd(y0);
        if (fix_i >= 0 && decoded >= LRG_FIXES[fix_i].first && decoded <= LRG_FIXES[fix_i].last) fix_lines(y0);
        hd_frame = decoded;
    }
    *ow = hd_w;
    *oh = hd_h;
    return hd;
}

#ifndef __wasm__
/* ---- --fix-lrg-video IN OUT: a copy of one of LRG_FIXES' files with the lines drawn again in its frames, for the
   Steam patcher (tools/steam_patcher.py): the Theora stream decoded, the fixed frames' rows changed, everything encoded
   again; the other streams (the Vorbis sound) copied page by page as they were.  Limited Run's own player gets the copy
   through the hook (port2/steam/lrg_hook.c), the port through --lrg-fixed.  Prints "progress N/M". */
#include <theora/theoraenc.h>

/* Turns a colour into the video's format. */
static void rgb_to_yuv(const unsigned char *p, int *y, int *u, int *v) {
    int r = p[0], g = p[1], b = p[2];
    *y = ((66 * r + 129 * g + 25 * b + 128) >> 8) + 16;
    *u = ((-38 * r - 74 * g + 112 * b + 128) >> 8) + 128;
    *v = ((112 * r - 94 * g - 18 * b + 128) >> 8) + 128;
}

/* Writes a page to the video file. */
static int write_page(FILE *o, const ogg_page *og) {
    return fwrite(og->header, 1, og->header_len, o) == (size_t)og->header_len &&
           fwrite(og->body, 1, og->body_len, o) == (size_t)og->body_len;
}

/* Makes a repaired copy of one of LRG's videos. */
int port_lrg_fix_video(const char *in, const char *out) {
    const char *base = strrchr(in, '/'), *b2 = strrchr(in, '\\');
    if (b2 > base) base = b2;
    base = base ? base + 1 : in;
    fix_i = -1;
    for (int f = 0; f < (int)(sizeof LRG_FIXES / sizeof LRG_FIXES[0]); f++)
        if (!strcmp(LRG_FIXES[f].ogv, base)) fix_i = f;
    if (fix_i < 0) {
        fprintf(stderr, "fix-lrg-video: %s has nothing to fix\n", base);
        return 0;
    }
    FILE *o = 0;   /* (written in place, deleted when it fails: rename() is the game's BIOS stub in the port's link) */
    fp = fopen(in, "rb");
    if (fp) o = fopen(out, "wb");
    if (!fp || !o) {
        fprintf(stderr, "fix-lrg-video: cannot open %s\n", fp ? out : in);
        if (fp) fclose(fp);
        fp = 0;
        return 0;
    }
    fseek(fp, 0, SEEK_END);
    long total = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    ogg_sync_init(&oy);
    th_info_init(&ti);
    th_comment_init(&tc);
    ogg_stream_state eo;
    th_enc_ctx *te = 0;
    th_ycbcr_buffer mine;
    unsigned char *pend = 0;
    ogg_packet pend_op;
    int theora = -1, headers_out = 0, n = 0, ok = 1, have_pend = 0, last_pc = -1;
    memset(mine, 0, sizeof mine);
    memset(&pend_op, 0, sizeof pend_op);
    ogg_page og;
    ogg_packet op;
    hd = 0;
    while (ok && read_page(&og)) {
        int serial = ogg_page_serialno(&og);
        if (theora < 0 && ogg_page_bos(&og)) {
            ogg_stream_init(&to, serial);
            ogg_stream_pagein(&to, &og);
            if (ogg_stream_packetout(&to, &op) == 1 && th_decode_headerin(&ti, &tc, &ts, &op) > 0) {
                theora = serial;
                have_stream = 1;
                th_info ei = ti;                 /* the same picture, rate and aspect, at a high quality */
                ei.target_bitrate = 0;
                ei.quality = 56;
                te = th_encode_alloc(&ei);
                int sp = 0;                       /* the fastest speed level: a few minutes less, the same quality */
                if (te && th_encode_ctl(te, TH_ENCCTL_GET_SPLEVEL_MAX, &sp, sizeof sp) == 0)
                    th_encode_ctl(te, TH_ENCCTL_SET_SPLEVEL, &sp, sizeof sp);
                ogg_stream_init(&eo, serial);
                th_comment ec;
                th_comment_init(&ec);
                ogg_packet hp;
                if (!te || th_encode_flushheader(te, &ec, &hp) <= 0) ok = 0;   /* the info header: its own page */
                else {
                    ogg_stream_packetin(&eo, &hp);
                    ogg_page hpg;
                    while (ogg_stream_flush(&eo, &hpg)) ok &= write_page(o, &hpg);
                }
                while (ok && th_encode_flushheader(te, &ec, &hp) > 0) ogg_stream_packetin(&eo, &hp);  /* the next two: later */
                th_comment_clear(&ec);
                continue;
            }
            ogg_stream_clear(&to);
            ok &= write_page(o, &og);           /* another stream's first page */
            continue;
        }
        if (serial != theora) {
            ok &= write_page(o, &og);
            continue;
        }
        if (!headers_out) {                     /* the first page after the first pages: our comment and setup */
            ogg_page hpg;
            while (ogg_stream_flush(&eo, &hpg)) ok &= write_page(o, &hpg);
            headers_out = 1;
        }
        ogg_stream_pagein(&to, &og);
        while (ok && ogg_stream_packetout(&to, &op) == 1) {
            if (!td) {
                int r = th_decode_headerin(&ti, &tc, &ts, &op);
                if (r > 0) continue;
                if (r < 0) {
                    ok = 0;
                    break;
                }
                td = th_decode_alloc(&ti, ts);
                if (!td || ti.pic_width != LRG_W || ti.pic_height != LRG_H || ti.pixel_fmt != TH_PF_420) {
                    ok = 0;
                    break;
                }
            }
            if (th_decode_packetin(td, &op, 0) < 0) continue;
            th_decode_ycbcr_out(td, yuv);
            th_ycbcr_buffer *src = &yuv;
            if (n >= LRG_FIXES[fix_i].first && n <= LRG_FIXES[fix_i].last) {
                /* the picture in RGB (hd: the 1558 columns, 1:1), fixed; the rows of the hole back to YUV in a copy */
                int pw = LRG_X1 - LRG_X0;
                if (!hd) {
                    hd_w = pic_w = pw, hd_h = LRG_H, pic_x = 0;
                    hd = malloc((size_t)hd_w * hd_h * 3);
                    for (int c = 0; c < 3 && hd; c++) {
                        mine[c] = yuv[c];
                        mine[c].data = malloc((size_t)yuv[c].stride * yuv[c].height);
                        if (!mine[c].data) ok = 0;
                    }
                    if (!hd) ok = 0;
                    if (!ok) break;
                }
                for (int c = 0; c < 3; c++) memcpy(mine[c].data, yuv[c].data, (size_t)yuv[c].stride * yuv[c].height);
                yuv_to_hd(0);
                unsigned char *before = malloc((size_t)pw * (FX_R1 - FX_R0) * 3);
                if (!before) {
                    ok = 0;
                    break;
                }
                memcpy(before, hd + (size_t)FX_R0 * hd_w * 3, (size_t)pw * (FX_R1 - FX_R0) * 3);
                fix_lines(0);
                int ox = ti.pic_x, oy = ti.pic_y;
                for (int y = FX_R0; y < FX_R1; y += 2)
                    for (int x = 0; x < pw; x += 2) {
                        int changed = 0, su = 0, sv = 0, k = 0;
                        for (int dy = 0; dy < 2; dy++)
                            for (int dx = 0; dx < 2 && x + dx < pw; dx++) {
                                size_t i = ((size_t)(y + dy) * hd_w + x + dx) * 3;
                                if (memcmp(hd + i, before + i - (size_t)FX_R0 * hd_w * 3, 3)) changed = 1;
                            }
                        if (!changed) continue;
                        for (int dy = 0; dy < 2; dy++)
                            for (int dx = 0; dx < 2 && x + dx < pw; dx++) {
                                int Y, U, V;
                                rgb_to_yuv(hd + ((size_t)(y + dy) * hd_w + x + dx) * 3, &Y, &U, &V);
                                mine[0].data[(size_t)(oy + y + dy) * mine[0].stride + ox + LRG_X0 + x + dx] = clamp8(Y);
                                su += U, sv += V, k++;
                            }
                        size_t ci = (size_t)((oy + y) >> 1) * mine[1].stride + ((ox + LRG_X0 + x) >> 1);
                        mine[1].data[ci] = clamp8((su + k / 2) / k);
                        mine[2].data[ci] = clamp8((sv + k / 2) / k);
                    }
                free(before);
                src = &mine;
            }
            n++;
            if (th_encode_ycbcr_in(te, *src) < 0) {
                ok = 0;
                break;
            }
            ogg_packet ep;
            while (th_encode_packetout(te, 0, &ep) > 0) {
                if (have_pend) {                   /* one packet held back: the last one gets the end of stream mark */
                    ogg_stream_packetin(&eo, &pend_op);
                    ogg_page epg;
                    while (ogg_stream_pageout(&eo, &epg)) ok &= write_page(o, &epg);
                }
                free(pend);
                pend = malloc(ep.bytes ? ep.bytes : 1);
                if (!pend) {
                    ok = 0;
                    break;
                }
                memcpy(pend, ep.packet, ep.bytes);
                pend_op = ep;
                pend_op.packet = pend;
                have_pend = 1;
            }
        }
        int pc = total > 0 ? (int)(ftell(fp) * 100.0 / total) : 0;
        if (pc != last_pc) {
            printf("progress %d/100\n", pc);
            fflush(stdout);
            last_pc = pc;
        }
    }
    if (ok && have_pend) {
        pend_op.e_o_s = 1;
        ogg_stream_packetin(&eo, &pend_op);
    }
    if (te) {
        ogg_page epg;
        while (ogg_stream_flush(&eo, &epg)) ok &= write_page(o, &epg);
        ogg_stream_clear(&eo);
        th_encode_free(te);
    }
    ok &= theora >= 0 && td && n > LRG_FIXES[fix_i].last;
    free(pend);
    for (int c = 0; c < 3; c++) free(mine[c].data);
    free(hd);
    hd = 0;
    close_file();
    if (fclose(o) != 0) ok = 0;
    if (!ok) {
        remove(out);
        fprintf(stderr, "fix-lrg-video: %s could not be made\n", out);
        return 0;
    }
    printf("progress 100/100\nfix-lrg-video: %s (%d frames)\n", out, n);
    return 1;
}
#endif
