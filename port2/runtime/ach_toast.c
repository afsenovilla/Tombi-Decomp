/* The port's own achievement pop-up (Steam).
 *
 * Steam draws its achievement pop-up in the overlay of the process it started, Limited Run's Tomba.exe, whose window is
 * hidden while the port plays: the achievement reaches Steam, the pop-up shows nowhere (the user, 2026-12-12, also
 * when the port sets the achievement itself, runtime/steam_win32.c).  So the port shows one of its own, in the style
 * the user picked (2026-12-13): Limited Run's yellow box with a dark brown edge, Luckiest Guy letters (the font of
 * runtime/movie_subs.c), the achievement's icon on the left, "ACHIEVEMENT UNLOCKED!" over its name, both in Steam's
 * language for the game.  It drops in at the top centre of the picture with a small bounce, stays, and goes back up
 * (4 s); several wait their turn.  With it, Steam's own achievement sound (its steamui\sounds folder, read on the
 * player's PC, never shipped), mixed over the game by shims/sound.c.
 *
 * Names and icons come from Steam at run time (steam_win32.c: GetAchievementDisplayAttribute "name",
 * GetAchievementIcon); nothing of them is in the port.
 *
 * port_toast_push() queues one (any thread).  port_toast_overlay() is called by the presenters (runtime/sdl.c for the
 * software renderer, shims/gpu_gl.c for OpenGL) once a presented frame, as the subtitles are, and gives the image
 * (RGBA8, straight alpha) with where it goes in the picture this frame; NULL: none.  The image is redrawn only for a new
 * pop-up or a new picture height.  --no-achievement-popup: none (the patcher's "Show achievements" off).  --toast-test FRAME:TITLE|NAME[|ICON] shows one (tests; ICON: 64x64 raw RGBA). */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern unsigned long long port_time_us(void);
extern void port_printf(const char *fmt, ...);
extern int port_frame, port_verbose;
float port_lg_ascent(float em);
float port_lg_width(const char *text, float em);
int port_lg_has_all(const char *text);
void port_lg_draw(unsigned char *cov, int W, int H, const char *text, float em, float x, int base);
double port_lg_sqrt(double x);
void port_sound_effect(const short *pcm, unsigned frames, unsigned rate);

/* ---- the queue */
typedef struct {
    char title[320], name[192];   /* (title: the line under the name, the description) */
    unsigned char *icon;                     /* RGBA, iw x ih (0: none) */
    int iw, ih;
} Toast;
#define NQ 8
static Toast q[NQ];
static int q_head, q_n;
static volatile int q_lock;
/* Takes the lock of the queue. */
static void lock(void) { while (__sync_lock_test_and_set(&q_lock, 1)); }
/* Lets go of the lock of the queue. */
static void unlock(void) { __sync_lock_release(&q_lock); }

int port_toast_off;                          /* --no-achievement-popup (the Steam patcher's option) */

/* Adds an achievement pop-up to the queue. */
void port_toast_push(const char *title, const char *name, const unsigned char *icon, int iw, int ih) {
    Toast t;
    if (port_toast_off) return;
    memset(&t, 0, sizeof t);
    snprintf(t.title, sizeof t.title, "%s", title ? title : "");
    snprintf(t.name, sizeof t.name, "%s", name ? name : "");
    if (icon && iw > 0 && ih > 0 && iw <= 1024 && ih <= 1024 && (t.icon = malloc((size_t)iw * ih * 4))) {
        memcpy(t.icon, icon, (size_t)iw * ih * 4);
        t.iw = iw;
        t.ih = ih;
    }
    lock();
    if (q_n < NQ) {
        q[(q_head + q_n) % NQ] = t;
        q_n++;
        t.icon = 0;
    }
    unlock();
    free(t.icon);
}
/* Takes the next pop-up out of the queue. */
static int pop(Toast *t) {
    int ok = 0;
    lock();
    if (q_n) {
        *t = q[q_head];
        q_head = (q_head + 1) % NQ;
        q_n--;
        ok = 1;
    }
    unlock();
    return ok;
}

/* ---- "Achievement unlocked!" in Steam's language for the game (ISteamApps::GetCurrentGameLanguage's names) */
const char *port_toast_title(const char *steam_lang) {
    static const char *const T[][2] = {
        { "spanish", "\xC2\xA1Logro desbloqueado!" },
        { "latam", "\xC2\xA1Logro desbloqueado!" },
        { "french", "Succ\xC3\xA8s d\xC3\xA9" "bloqu\xC3\xA9 !" },
        { "german", "Errungenschaft freigeschaltet!" },
        { "italian", "Obiettivo sbloccato!" },
        { "portuguese", "Conquista desbloqueada!" },
        { "brazilian", "Conquista desbloqueada!" },
        { "dutch", "Prestatie ontgrendeld!" },
        { "swedish", "Prestation uppl\xC3\xA5st!" },
        { "danish", "Pr\xC3\xA6station l\xC3\xA5st op!" },
        { "polish", "Osi\xC4\x85gni\xC4\x99" "cie odblokowane!" },
    };
    if (steam_lang)
        for (int i = 0; i < (int)(sizeof T / sizeof T[0]); i++)
            if (!strcmp(steam_lang, T[i][0])) return T[i][1];
    return "Achievement unlocked!";
}

/* ---- the sound: a RIFF WAVE file's bytes, 16-bit PCM, mono or stereo, any rate */
static short *snd;
static unsigned snd_frames, snd_rate;
/* Reads a 32-bit value from a file. */
static uint32_t rd32(const unsigned char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
/* Loads the pop-up's sound from a WAV file in memory. */
int port_toast_sound_wav(const unsigned char *d, long n) {
    int ch = 0, bits = 0, fmt = 0;
    unsigned rate = 0;
    if (n < 12 || memcmp(d, "RIFF", 4) || memcmp(d + 8, "WAVE", 4)) return 0;
    for (long p = 12; p + 8 <= n;) {
        uint32_t len = rd32(d + p + 4);
        const unsigned char *c = d + p + 8;
        if (len > (uint32_t)(n - p - 8)) len = (uint32_t)(n - p - 8);
        if (!memcmp(d + p, "fmt ", 4) && len >= 16) {
            fmt = c[0] | c[1] << 8;
            ch = c[2] | c[3] << 8;
            rate = rd32(c + 4);
            bits = c[14] | c[15] << 8;
        } else if (!memcmp(d + p, "data", 4) && fmt == 1 && bits == 16 && (ch == 1 || ch == 2) && rate) {
            unsigned frames = len / (2u * ch);
            short *pcm = malloc((size_t)frames * 4 + 4);
            if (!pcm) return 0;
            for (unsigned i = 0; i < frames; i++) {
                const unsigned char *s = c + (size_t)i * 2 * ch;
                short l = (short)(s[0] | s[1] << 8), r = ch == 2 ? (short)(s[2] | s[3] << 8) : l;
                pcm[2 * i] = l;
                pcm[2 * i + 1] = r;
            }
            snd = pcm;   /* (set once, before any pop-up; never freed) */
            snd_frames = frames;
            snd_rate = rate;
            return 1;
        }
        p += 8 + len + (len & 1);
    }
    return 0;
}
/* a sound made by the port (achievements.c, ach_sound.inc), when no file gave one */
int port_toast_has_sound(void) { return snd != 0; }
/* Sets the pop-up's sound from samples. */
void port_toast_sound_set(short *pcm, unsigned frames, unsigned rate) {
    snd = pcm;
    snd_frames = frames;
    snd_rate = rate;
}
/* Loads the pop-up's sound from a WAV file. */
int port_toast_sound_file(const char *path) {
    FILE *f = fopen(path, "rb");
    long n;
    unsigned char *d;
    int ok = 0;
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n > 0 && n < (16 << 20) && (d = malloc((size_t)n))) {
        if (fread(d, 1, (size_t)n, f) == (size_t)n) ok = port_toast_sound_wav(d, n);
        free(d);
    }
    fclose(f);
    return ok;
}

/* ---- --toast-test FRAME:TITLE|NAME[|ICON] */
static int test_frame = -1;
static char test_spec[512];
/* Shows a pop-up at a frame (tests). */
int port_toast_test(const char *spec) {
    const char *c = strchr(spec, ':');
    if (!c) return 0;
    test_frame = atoi(spec);
    snprintf(test_spec, sizeof test_spec, "%s", c + 1);
    return 1;
}
/* Makes the pop-up of the test. */
static void test_push(void) {
    char title[320] = "", name[192] = "", icon_path[256] = "";
    unsigned char icon[64 * 64 * 4];
    int have_icon = 0;
    const char *a = test_spec, *b = strchr(a, '|'), *e;
    if (!b) return;
    snprintf(title, sizeof title, "%.*s", (int)(b - a), a);
    e = strchr(b + 1, '|');
    snprintf(name, sizeof name, "%.*s", (int)(e ? e - b - 1 : (long)strlen(b + 1)), b + 1);
    if (e) {
        FILE *f;
        snprintf(icon_path, sizeof icon_path, "%s", e + 1);
        if ((f = fopen(icon_path, "rb"))) {
            have_icon = fread(icon, 1, sizeof icon, f) == sizeof icon;
            fclose(f);
        }
    }
    if (!have_icon)   /* a plain stand-in */
        for (int y = 0; y < 64; y++)
            for (int x = 0; x < 64; x++) {
                unsigned char *p = icon + (y * 64 + x) * 4;
                p[0] = (unsigned char)(60 + x * 2);
                p[1] = (unsigned char)(90 + y);
                p[2] = 160;
                p[3] = 255;
            }
    port_toast_push(title, name, icon, 64, 64);
}

/* ---- drawing.  Sizes in the units of the 1920x1080 design (box 760 x 140), scaled by S = picture height / 1080 x 0.7
   (the size the user chose) */
#define K 0.7f
#define BOX_W 760
#define BOX_H 140
#define PAD 40                               /* room for the shadow around the box */
static float S;
static int IW, IH;
static float *L;                             /* premultiplied RGBA, IW x IH */

/* Keeps a value inside its limits. */
static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
/* coverage of pixel (x, y) by a rounded rectangle (design units, relative to the box's top-left) */
static float rrect(int px, int py, float x0, float y0, float x1, float y1, float r) {
    float X = (px + 0.5f) / S - PAD, Y = (py + 0.5f) / S - PAD;
    float cx = (x0 + x1) / 2, cy = (y0 + y1) / 2,
          qx = (X > cx ? X - cx : cx - X) - ((x1 - x0) / 2 - r),
          qy = (Y > cy ? Y - cy : cy - Y) - ((y1 - y0) / 2 - r);
    float ox = qx > 0 ? qx : 0, oy = qy > 0 ? qy : 0;
    float d = (float)port_lg_sqrt((double)(ox * ox + oy * oy)) + (qx > qy ? (qx < 0 ? qx : 0) : (qy < 0 ? qy : 0)) - r;
    return clampf(0.5f - d * S, 0, 1);     /* (d in design units; one pixel of soft edge) */
}
/* paints colour (0..255) at alpha a (0..1) over pixel i */
static void over(int i, float r, float g, float b, float a) {
    float *p = L + 4 * i;
    if (a <= 0) return;
    p[0] = r / 255 * a + p[0] * (1 - a);
    p[1] = g / 255 * a + p[1] * (1 - a);
    p[2] = b / 255 * a + p[2] * (1 - a);
    p[3] = a + p[3] * (1 - a);
}
/* box blur of a float plane, radius rad, along rows then columns */
static void blur(float *m, int w, int h, int rad) {
    float *t = malloc(sizeof(float) * (size_t)(w > h ? w : h));
    if (!t || rad < 1) {
        free(t);
        return;
    }
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            float s = 0;
            for (int k = -rad; k <= rad; k++) {
                int X = x + k;
                if (X >= 0 && X < w) s += m[y * w + X];
            }
            t[x] = s / (2 * rad + 1);
        }
        memcpy(m + y * w, t, sizeof(float) * w);
    }
    for (int x = 0; x < w; x++) {
        for (int y = 0; y < h; y++) {
            float s = 0;
            for (int k = -rad; k <= rad; k++) {
                int Y = y + k;
                if (Y >= 0 && Y < h) s += m[Y * w + x];
            }
            t[y] = s / (2 * rad + 1);
        }
        for (int y = 0; y < h; y++) m[y * w + x] = t[y];
    }
    free(t);
}
/* the text in capitals (ASCII, Latin-1, Latin Extended-A) */
static int utf8_get(const char **s) {
    const unsigned char *p = (const unsigned char *)*s;
    int c = *p++;
    if (c >= 0xF0 && p[0] && p[1] && p[2]) c = (c & 7) << 18 | (p[0] & 63) << 12 | (p[1] & 63) << 6 | (p[2] & 63), p += 3;
    else if (c >= 0xE0 && p[0] && p[1]) c = (c & 15) << 12 | (p[0] & 63) << 6 | (p[1] & 63), p += 2;
    else if (c >= 0xC0 && p[0]) c = (c & 31) << 6 | (p[0] & 63), p += 1;
    *s = (const char *)p;
    return c;
}
/* Writes a letter as UTF-8. Returns its length. */
static int utf8_put(char *o, int c) {
    if (c < 0x80) return o[0] = (char)c, 1;
    if (c < 0x800) return o[0] = (char)(0xC0 | c >> 6), o[1] = (char)(0x80 | (c & 63)), 2;
    if (c < 0x10000)
        return o[0] = (char)(0xE0 | c >> 12), o[1] = (char)(0x80 | (c >> 6 & 63)), o[2] = (char)(0x80 | (c & 63)), 3;
    return o[0] = (char)(0xF0 | c >> 18), o[1] = (char)(0x80 | (c >> 12 & 63)), o[2] = (char)(0x80 | (c >> 6 & 63)),
           o[3] = (char)(0x80 | (c & 63)), 4;
}
/* Writes a text in capitals. */
static void upper(char *o, int cap, const char *s) {
    int n = 0;
    while (*s && n + 5 < cap) {
        int c = utf8_get(&s);
        if (c >= 'a' && c <= 'z') c -= 32;
        else if (c >= 0xE0 && c <= 0xFE && c != 0xF7) c -= 32;
        else if (c == 0xFF) c = 0x178;
        else if ((c >= 0x100 && c <= 0x137) || (c >= 0x14A && c <= 0x177)) c &= ~1;
        else if ((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E)) c -= !(c & 1);
        n += utf8_put(o + n, c);
    }
    o[n] = 0;
}
/* one line of letters in colour (r, g, b) with a dark outline of radius ol (design units): x, top in design units */
static void text(const char *t, float em, float x, float top, int r, int g, int b) {
    unsigned char *cov = calloc((size_t)IW * IH, 1), *out;
    if (!cov) return;
    float e = em * S;
    port_lg_draw(cov, IW, IH, t, e, (x + PAD) * S, (int)((top + PAD) * S + port_lg_ascent(e) + 0.5f));
    /* the outline: as the mock-up's (Pillow, the text drawn again at offsets up to 4 units) */
    int R = (int)(4 * S + 0.5f);
    if (R < 1) R = 1;
    if ((out = calloc((size_t)IW * IH, 1))) {
        float rr = R + 0.5f;
        for (int y = 0; y < IH; y++)
            for (int xx = 0; xx < IW; xx++) {
                int best = 0;
                for (int dy = -R - 1; dy <= R + 1 && best < 255; dy++) {
                    int Y = y + dy;
                    if (Y < 0 || Y >= IH) continue;
                    for (int dx = -R - 1; dx <= R + 1; dx++) {
                        int X = xx + dx;
                        if (X < 0 || X >= IW) continue;
                        int v = cov[Y * IW + X];
                        if (!v) continue;
                        float d = (float)port_lg_sqrt((double)(dx * dx + dy * dy)) - rr;
                        if (d >= 1) continue;
                        if (d > 0) v = (int)(v * (1 - d));
                        if (v > best) best = v;
                    }
                }
                out[y * IW + xx] = (unsigned char)best;
            }
        for (int i = 0; i < IW * IH; i++) over(i, 90, 40, 10, out[i] / 255.0f);
        free(out);
    }
    for (int i = 0; i < IW * IH; i++) over(i, (float)r, (float)g, (float)b, cov[i] / 255.0f);
    free(cov);
}

/* the words of t on lines no wider than maxw at size sz (design units), at most max lines (the last takes the rest);
   the number of lines */
static int wrap_lines(const char *t, int sz, float maxw, char (*ln)[256], int max) {
    int n = 0;
    ln[0][0] = 0;
    while (*t == ' ') t++;
    while (*t && n < max) {
        const char *e = strchr(t, ' ');
        int wl = e ? (int)(e - t) : (int)strlen(t);
        char tryl[256];
        if (!ln[n][0]) snprintf(tryl, sizeof tryl, "%.*s", wl, t);
        else snprintf(tryl, sizeof tryl, "%s %.*s", ln[n], wl, t);
        if (ln[n][0] && port_lg_width(tryl, sz * S) > maxw && n + 1 < max) {
            ln[++n][0] = 0;
            continue;
        }
        memcpy(ln[n], tryl, sizeof tryl);
        t += wl;
        while (*t == ' ') t++;
    }
    return ln[0][0] ? n + 1 : 0;
}
/* Width of the longest line. */
static float widest(char (*ln)[256], int n, int sz) {
    float w = 0;
    for (int k = 0; k < n; k++) {
        float x = port_lg_width(ln[k], sz * S);
        if (x > w) w = x;
    }
    return w;
}
static unsigned char *img;
static int img_w, img_h;

/* Draws the pop-up at the size of the picture. */
static int draw(const Toast *t, int pic_h) {
    S = pic_h / 1080.0f * K;
    IW = (int)((BOX_W + 2 * PAD) * S + 0.999f);
    IH = (int)((BOX_H + 2 * PAD) * S + 0.999f);
    free(L);
    if (!(L = calloc((size_t)IW * IH * 4, sizeof(float)))) return 0;
    /* the shadow: the box moved (6, 8), black at 140/255, blurred (three box blurs ~ a gaussian of 18 units) */
    float *m = malloc(sizeof(float) * (size_t)IW * IH);
    if (m) {
        for (int y = 0; y < IH; y++)
            for (int x = 0; x < IW; x++) m[y * IW + x] = rrect(x, y, 6, 8, BOX_W + 6, BOX_H + 8, 28);
        int rad = (int)(18 * S * 0.58f + 0.5f);   /* (sigma 18: three passes of radius sigma x sqrt(1/3)) */
        for (int k = 0; k < 3; k++) blur(m, IW, IH, rad);
        for (int i = 0; i < IW * IH; i++) over(i, 0, 0, 0, m[i] * 140 / 255);
        free(m);
    }
    /* the box: yellow, a 6-unit dark brown edge, a 3-unit light line 10 units inside */
    for (int y = 0; y < IH; y++)
        for (int x = 0; x < IW; x++) {
            int i = y * IW + x;
            float co = rrect(x, y, 0, 0, BOX_W, BOX_H, 28);
            if (co <= 0) continue;
            float ci = rrect(x, y, 6, 6, BOX_W - 6, BOX_H - 6, 22);
            over(i, 90, 40, 10, co);
            over(i, 250, 190, 40, ci * 250 / 255);
            float lo = rrect(x, y, 10, 10, BOX_W - 10, BOX_H - 10, 20) - rrect(x, y, 13, 13, BOX_W - 13, BOX_H - 13, 17);
            over(i, 255, 230, 140, lo);
        }
    /* the icon, 100 x 100 units at (22, 20), bilinear, with a 4-unit edge */
    {
        int x0 = (int)((PAD + 22) * S + 0.5f), y0 = (int)((PAD + 20) * S + 0.5f),
            x1 = (int)((PAD + 122) * S + 0.5f), y1 = (int)((PAD + 120) * S + 0.5f);
        int e = (int)(4 * S + 0.5f);
        if (e < 1) e = 1;
        for (int y = y0; y < y1 && y < IH; y++)
            for (int x = x0; x < x1 && x < IW; x++) {
                int i = y * IW + x;
                if (x < x0 + e || x >= x1 - e || y < y0 + e || y >= y1 - e) {
                    over(i, 90, 40, 10, 1);
                    continue;
                }
                if (!t->icon) {
                    over(i, 200, 140, 30, 1);
                    continue;
                }
                /* the area of the source under this pixel, averaged (the icon is 64 px: up or down) */
                float fx0 = (float)(x - x0) * t->iw / (x1 - x0), fx1 = (float)(x - x0 + 1) * t->iw / (x1 - x0),
                      fy0 = (float)(y - y0) * t->ih / (y1 - y0), fy1 = (float)(y - y0 + 1) * t->ih / (y1 - y0);
                float acc[4] = { 0, 0, 0, 0 }, wsum = 0;
                for (int sy = (int)fy0; sy < t->ih && sy < fy1; sy++)
                    for (int sx = (int)fx0; sx < t->iw && sx < fx1; sx++) {
                        float wx = clampf((sx + 1 < fx1 ? sx + 1 : fx1) - (sx > fx0 ? sx : fx0), 0, 1),
                              wy = clampf((sy + 1 < fy1 ? sy + 1 : fy1) - (sy > fy0 ? sy : fy0), 0, 1);
                        const unsigned char *s = t->icon + ((size_t)sy * t->iw + sx) * 4;
                        float w = wx * wy * s[3] / 255.0f;
                        acc[0] += s[0] * w, acc[1] += s[1] * w, acc[2] += s[2] * w, acc[3] += wx * wy * s[3] / 255.0f;
                        wsum += wx * wy;
                    }
                if (wsum > 0 && acc[3] > 0) over(i, acc[0] / acc[3], acc[1] / acc[3], acc[2] / acc[3], acc[3] / wsum);
            }
    }
    /* the texts (the user, 2026-12-17: no "Achievement unlocked!", the description instead): the name (yellow) at the
       top, 46 units, smaller if long, on two lines if it does not fit at 30; under it the description (white), up to
       26 units, wrapped onto as many lines as the box holds at the largest size that fits */
    {
        char N[512], D[512], ln[8][256];
        upper(N, sizeof N, t->name);
        upper(D, sizeof D, t->title);
        float maxw = (BOX_W - 150 - 30) * S;
        int nsz = 46, nl, top = 16;
        while (nsz > 30 && port_lg_width(N, nsz * S) > maxw) nsz -= 2;
        nl = wrap_lines(N, nsz, maxw, ln, 2);
        if (nl > 1) {   /* (two lines: as large as both fit) */
            while (nsz > 22 && (nl = wrap_lines(N, nsz, maxw, ln, 2)) > 0 && widest(ln, nl, nsz) > maxw) nsz -= 2;
            nl = wrap_lines(N, nsz, maxw, ln, 2);
        } else
            while (nsz > 22 && port_lg_width(N, nsz * S) > maxw) nsz -= 2;   /* (one long word) */
        int dsz = 26, dl = 0;
        float room = BOX_H - 14;
        if (*D) {
            for (; dsz >= 16; dsz -= 2) {
                dl = wrap_lines(D, dsz, maxw, ln + 2, 6);
                if (dl > 0 && top + nl * (nsz + 2) + 6 + dl * (dsz + 4) <= room && widest(ln + 2, dl, dsz) <= maxw) break;
            }
            if (dsz < 16) dsz = 16, dl = wrap_lines(D, dsz, maxw, ln + 2, 6);
        }
        float h = nl * (nsz + 2) + (dl ? 6 + dl * (dsz + 4) - 4 : 0), y = (BOX_H - h) / 2;
        if (y < 14) y = 14;
        for (int k = 0; k < nl; k++) text(ln[k], (float)nsz, 150, y + k * (nsz + 2), 255, 240, 120);
        y += nl * (nsz + 2) + 6;
        for (int k = 0; k < dl; k++) text(ln[2 + k], (float)dsz, 150, y + k * (dsz + 4), 255, 255, 255);
        if (!port_lg_has_all(N) || !port_lg_has_all(D))
            port_printf("[port] achievement pop-up: the font lacks letters of \"%s\"\n", t->name);
    }
    /* straight alpha, 8 bits */
    free(img);
    if (!(img = malloc((size_t)IW * IH * 4))) return 0;
    for (int i = 0; i < IW * IH; i++) {
        float a = L[4 * i + 3];
        unsigned char *o = img + 4 * i;
        if (a <= 0.0005f) {
            o[0] = o[1] = o[2] = o[3] = 0;
            continue;
        }
        for (int c = 0; c < 3; c++) o[c] = (unsigned char)clampf(L[4 * i + c] / a * 255 + 0.5f, 0, 255);
        o[3] = (unsigned char)clampf(a * 255 + 0.5f, 0, 255);
    }
    free(L);
    L = 0;
    img_w = IW;
    img_h = IH;
    return 1;
}

/* ---- the animation (seconds): 0.5 to drop in (an overshoot and a small swell as it lands), still until 3.6, 0.4 to go
   back up, a 0.3 gap before the next */
static Toast cur;
static int cur_on, cur_drawn_h;
static unsigned long long t0;

/* Curve of the pop-up's movement, which goes a little too far and comes back. */
static float back_out(float t) {
    const float s = 1.9f;
    t -= 1;
    return t * t * ((s + 1) * t + s) + 1;
}
static float sin_0_pi(float x) {   /* Bhaskara's approximation, 0..pi */
    const float P = 3.14159265f;
    return 16 * x * (P - x) / (5 * P * P - 4 * x * (P - x));
}

/* the pop-up for this frame: the image (w x h) shown at (x, y) of the picture, dw x dh on screen; NULL: none */
const unsigned char *port_toast_overlay(int pic_w, int pic_h, int *w, int *h, int *changed, int *x, int *y, int *dw,
                                        int *dh) {
    *changed = 0;
    if (test_frame >= 0 && port_frame >= test_frame) {
        extern void port_ach_sound_make(void);
        test_frame = -1;
        port_ach_sound_make();   /* (the port's own sound, as a real unlock has it) */
        test_push();
    }
    if (pic_h <= 0) return 0;
    if (!cur_on) {
        if (!pop(&cur)) return 0;
        cur_on = 1;
        cur_drawn_h = 0;
        t0 = 0;
    }
    /* (recording the window frame by frame, --dump-window: the game's clock, 50 a second, so a video made of the dumps
       at 50 fps shows the animation at its speed whatever the machine's) */
    extern const char *port_dump_window_dir;
    unsigned long long now = port_dump_window_dir ? (unsigned long long)port_frame * 20000ull + 1 : port_time_us();
    if (!t0) {
        t0 = now ? now : 1;
        if (snd) port_sound_effect(snd, snd_frames, snd_rate);
        if (port_verbose) port_printf("[port] achievement pop-up: %s\n", cur.name);
    }
    float t = (float)(now - t0) / 1e6f;
    if (t >= 4.3f) {
        free(cur.icon);
        cur.icon = 0;
        cur_on = 0;
        return 0;
    }
    if (t >= 4.0f) return 0;
    if (cur_drawn_h != pic_h) {
        if (!draw(&cur, pic_h)) return 0;
        cur_drawn_h = pic_h;
        *changed = 1;
    }
    float yin = 36 * pic_h / 1080.0f - PAD * S, yout = -(float)img_h - 10, yy, sc = 1;
    if (t < 0.5f) {
        yy = yout + (yin - yout) * back_out(t / 0.5f);
        sc = 1 + 0.08f * sin_0_pi(3.14159265f * t / 0.5f);
    } else if (t < 3.6f)
        yy = yin;
    else {
        float v = (t - 3.6f) / 0.4f;
        yy = yin + (yout - yin) * v * v * v;
    }
    *w = img_w;
    *h = img_h;
    *dw = (int)(img_w * sc + 0.5f);
    *dh = (int)(img_h * sc + 0.5f);
    *x = (pic_w - *dw) / 2;
    *y = (int)(yy + (yy < 0 ? -0.5f : 0.5f));
    return img;
}
