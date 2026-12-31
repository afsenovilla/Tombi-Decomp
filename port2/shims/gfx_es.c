/* Graphic redraws in the PAL disc's languages (--lang 1-8), generated natively from the user's own disc data: the C
 * twin of tools/gfx_es (NOW LOADING, LOAD / SAVE and TRY AGAIN in the language's words: CARGANDO, CARGAR / GUARDAR,
 * VUELVE A INTENTARLO in Spanish, CHARGEMENT, CHARGER / ENREGISTRER, RÉESSAYER in French...; see the module
 * docstrings there for what each redraw is, and their WORDS / LINES tables, mirrored here).
 *
 * The output is byte-identical to gfx_es.build(DATA, OUT, lang=N) (tools/) for the same data and every N: every Pillow
 * operation the Python uses is reimplemented here exactly as Pillow 12 / 13 does it (ImageDraw rectangle /
 * rounded_rectangle / polygon / ellipse / pieslice, Image.transform AFFINE + rotate(expand) with BICUBIC, resize BOX,
 * GaussianBlur, ImageChops.lighter), as are the parts of Python the result depends on: random.Random (MT19937, seeded
 * with an int), math.dist (CPython 3.12+'s vector_norm) and, where the Python iterates a set while drawing random
 * numbers (tryagain.colour), CPython's set iteration order (tuple hash + open addressing).  Where the Python breaks a
 * tie by dict order (cargando._shade / _family), the first pixel in raster order wins here: the check below shows that
 * no tie changes the result for the disc's data.
 * Any change to tools/gfx_es must be mirrored here.  Check (from the repository root, DATA = a tools/extract_data.py
 * folder), for N = 1 .. 8:
 *   cc -O2 -DGFX_ES_MAIN port2/shims/gfx_es.c -lm -o /tmp/gfx_es && /tmp/gfx_es DATA /tmp/c.tbtx N
 *   (cd tools && python3 -c "import gfx_es, sys; gfx_es.build(sys.argv[1], sys.argv[2], lang=int(sys.argv[3]))" \
 *        DATA /tmp/py.tbtx N)
 *   cmp /tmp/c.tbtx /tmp/py.tbtx
 *
 * No pixels are shipped: main.c calls port_gfx_es_load(lang) at startup with --lang 1-8, which reads the three source files
 * through port_cd_read_named (data/ folder or disc image) and hands the TBTK image to shims/gpu.c
 * (port_tex_patch_add_mem: the same keyed rects --patch-tex FILE loads; rects a --patch-tex file already provides win).
 *
 * Floating point must be plain IEEE double / float with no contraction (CMakeLists: -ffp-contract=off, and SSE2 math on
 * 32-bit x86): Pillow's C and Python's float do no fused multiply-adds and no x87 excess precision.  No libm: the port
 * links its own symbol resolution (port2/tools/gen2.py stubs what libc does not define), and a platform's sin / cos
 * could round differently anyway; the few functions needed are below.  sin / cos come from fdlibm: for a few of the
 * arguments used here they differ from glibc's in the last bit (the standalone build with -DGFX_ES_CHECKMATH lists
 * them), but nothing derived from them changes (ellipse bounds truncated to pixels, a matrix rounded to 15 digits,
 * half-plane tests), and every trig argument is a constant of the generator, independent of the disc data, so the
 * byte-identity check above covers them all.
 *
 * The drawing / resampling / blur code below is adapted from Pillow (src/libImaging Draw.c, Geometry.c, Resample.c,
 * BoxBlur.c and PIL/ImageDraw.py, Image.py), under its MIT-CMU licence:
 *   Copyright (c) 1997-2011 by Secret Labs AB, Copyright (c) 1995-2011 by Fredrik Lundh and contributors,
 *   Copyright (c) 2010 by Jeffrey A. Clark and contributors.
 *   Permission to use, copy, modify and distribute this software and its documentation for any purpose and without fee
 *   is hereby granted, provided that the above copyright notice appears in all copies, and that both that copyright
 *   notice and this permission notice appear in supporting documentation, and that the name of Secret Labs AB or the
 *   author not be used in advertising or publicity pertaining to distribution of the software without specific,
 *   written prior permission.  SECRET LABS AB AND THE AUTHOR DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE,
 *   INCLUDING ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS.  IN NO EVENT SHALL SECRET LABS AB OR THE AUTHOR BE
 *   LIABLE FOR ANY SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA
 *   OR PROFITS, WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN CONNECTION
 *   WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */
#if defined(__clang__)
#pragma STDC FP_CONTRACT OFF
#endif
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

static int g_err;    /* set by anything the Python would have raised on: that part is skipped */

/* ================================================================== math without libm */
static double g_fabs(double x) { return x < 0 ? -x : x; }
/* exact for |x| < 2^31 (every use here); larger values are returned as they are */
static double g_trunc(double x) { return (x > -2147483648.0 && x < 2147483647.0) ? (double)(int)x : x; }
/* floor() computed the same way on every platform. */
static double g_floor(double x) {
    double t = g_trunc(x);
    return t > x ? t - 1.0 : t;
}
/* ceil() computed the same way on every platform. */
static double g_ceil(double x) {
    double t = g_trunc(x);
    return t < x ? t + 1.0 : t;
}
/* The larger of two numbers. */
static double g_fmax(double a, double b) { return a > b ? a : b; }
/* The smaller of two numbers. */
static double g_fmin(double a, double b) { return a < b ? a : b; }
/* Rounds to the nearest whole number, halves away from zero. */
static long g_lround(double x) {
    double t = g_trunc(x),
           d = x - t;
    if (d >= 0.5) t += 1.0;
    else if (d <= -0.5) t -= 1.0;
    return (long)t;
}
/* Rounds a float to the nearest whole number, halves away from zero. */
static float g_roundf(float x) {
    float t = (float)g_trunc(x),
          d = x - t;
    if (d >= 0.5f) t += 1.0f;
    else if (d <= -0.5f) t -= 1.0f;
    return t;
}
static double g_fmod(double x, double y) {     /* y > 0, |x| / y < 2^31 */
    double ax = g_fabs(x),
           r = ax - g_trunc(ax / y) * y;
    if (r < 0) r += y;
    else if (r >= y) r -= y;
    return x < 0 ? -r : r;
}
static double g_sqrt(double x) { return __builtin_sqrt(x); }     /* an instruction (IEEE, correctly rounded) */
/* math.dist(a, b) in 2D as CPython 3.12+ computes it (Modules/mathmodule.c vector_norm: scaled by a power of two,
   squares and sums in double length, one differential correction; dl_mul's exact product by Dekker's split, which
   gives the same low part as the fma CPython uses) */
static void dl_mul(double x, double y, double *hi, double *lo) {
    const double SPLIT = 134217729.0;       /* 2^27 + 1 */
    double z = x * y,
           c = SPLIT * x,
           xh = c - (c - x),
           xl = x - xh,
           d = SPLIT * y,
           yh = d - (d - y),
           yl = y - yh;
    *hi = z;
    *lo = ((xh * yh - z) + xh * yl + xl * yh) + xl * yl;
}
/* Distance between two points, computed as Python's math.dist does. */
static double py_dist(double ax, double ay, double bx, double by) {
    double v[2], mx, scale, csum = 1.0, frac1 = 0.0, frac2 = 0.0, h, x, ph, pl, sh;
    uint64_t u;
    int e, i;
    v[0] = g_fabs(ax - bx);
    v[1] = g_fabs(ay - by);
    mx = v[0] > v[1] ? v[0] : v[1];
    if (mx == 0.0) return 0.0;
    memcpy(&u, &mx, 8);
    e = (int)((u >> 52) & 0x7ff) - 1022;          /* frexp's exponent (mx is a normal number here) */
    u = (uint64_t)(1023 - e) << 52;               /* ldexp(1.0, -e) */
    memcpy(&scale, &u, 8);
    for (i = 0; i < 2; i++) {
        x = v[i] * scale;
        dl_mul(x, x, &ph, &pl);
        sh = csum + ph;
        frac2 += (csum - sh) + ph;
        csum = sh;
        frac1 += pl;
    }
    h = g_sqrt(csum - 1.0 + (frac1 + frac2));
    dl_mul(-h, h, &ph, &pl);
    sh = csum + ph;
    frac2 += (csum - sh) + ph;
    csum = sh;
    frac1 += pl;
    x = csum - 1.0 + (frac1 + frac2);
    h += x / (2.0 * h);
    return h / scale;
}
/* sin / cos: fdlibm 5.3 (k_sin.c, k_cos.c, e_rem_pio2.c medium path, s_sin.c, s_cos.c), for |x| < 2^19 * pi / 2:
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.  Developed at SunSoft, a Sun Microsystems, Inc.
 * business.  Permission to use, copy, modify, and distribute this software is freely granted, provided that this
 * notice is preserved. */
static uint32_t g_hi(double x) {
    uint64_t u;
    memcpy(&u, &x, 8);
    return (uint32_t)(u >> 32);
}
/* Builds a double from its high 32 bits. */
static double g_with_hi(uint32_t hi) {
    uint64_t u = (uint64_t)hi << 32;
    double x;
    memcpy(&x, &u, 8);
    return x;
}
/* Sine of a small angle (polynomial core). */
static double k_sin(double x, double y, int iy) {
    const double S1 = -1.66666666666666324348e-01, S2 = 8.33333333332248946124e-03, S3 = -1.98412698298579493134e-04,
                 S4 = 2.75573137070700676789e-06, S5 = -2.50507602534068634195e-08, S6 = 1.58969099521155010221e-10;
    double z, r, v;
    if ((g_hi(x) & 0x7fffffff) < 0x3e400000 && (int)x == 0) return x;
    z = x * x;
    v = z * x;
    r = S2 + z * (S3 + z * (S4 + z * (S5 + z * S6)));
    if (iy == 0) return x + v * (S1 + z * r);
    return x - ((z * (0.5 * y - v * r) - y) - v * S1);
}
/* Cosine of a small angle (polynomial core). */
static double k_cos(double x, double y) {
    const double C1 = 4.16666666666666019037e-02, C2 = -1.38888888888741095749e-03, C3 = 2.48015872894767294178e-05,
                 C4 = -2.75573143513906633035e-07, C5 = 2.08757232129817482790e-09, C6 = -1.13596475577881948265e-11;
    double a, hz, z, r, qx;
    uint32_t ix = g_hi(x) & 0x7fffffff;
    if (ix < 0x3e400000 && (int)x == 0) return 1.0;
    z = x * x;
    r = z * (C1 + z * (C2 + z * (C3 + z * (C4 + z * (C5 + z * C6)))));
    if (ix < 0x3FD33333) return 1.0 - (0.5 * z - (z * r - x * y));
    qx = ix > 0x3fe90000 ? 0.28125 : g_with_hi(ix - 0x00200000);
    hz = 0.5 * z - qx;
    a = 1.0 - qx;
    return a - (hz - (z * r - x * y));
}
static int rem_pio2(double x, double *y) {     /* pi/4 < |x| < 2^19 * pi / 2 */
    const double invpio2 = 6.36619772367581382433e-01, pio2_1 = 1.57079632673412561417e+00,
                 pio2_1t = 6.07710050650619224932e-11, pio2_2 = 6.07710050630396597660e-11,
                 pio2_2t = 2.02226624879595063154e-21, pio2_3 = 2.02226624871116645580e-21,
                 pio2_3t = 8.47842766036889956997e-32;
    double t = g_fabs(x),
           r,
           w,
           fn;
    int n, i, j;
    n = (int)(t * invpio2 + 0.5);
    fn = (double)n;
    r = t - fn * pio2_1;
    w = fn * pio2_1t;
    j = (int)((g_hi(x) & 0x7fffffff) >> 20);
    y[0] = r - w;
    i = j - (int)((g_hi(y[0]) >> 20) & 0x7ff);
    if (i > 16) {
        t = r;
        w = fn * pio2_2;
        r = t - w;
        w = fn * pio2_2t - ((t - r) - w);
        y[0] = r - w;
        i = j - (int)((g_hi(y[0]) >> 20) & 0x7ff);
        if (i > 49) {
            t = r;
            w = fn * pio2_3;
            r = t - w;
            w = fn * pio2_3t - ((t - r) - w);
            y[0] = r - w;
        }
    }
    y[1] = (r - y[0]) - w;
    if (x < 0) {
        y[0] = -y[0];
        y[1] = -y[1];
        return -n;
    }
    return n;
}
/* Sine, with the same result on every platform. */
static double g_sin(double x) {
    double y[2];
    if ((g_hi(x) & 0x7fffffff) <= 0x3fe921fb) return k_sin(x, 0.0, 0);
    switch (rem_pio2(x, y) & 3) {
        case 0: return k_sin(y[0], y[1], 1);
        case 1: return k_cos(y[0], y[1]);
        case 2: return -k_sin(y[0], y[1], 1);
        default: return -k_cos(y[0], y[1]);
    }
}
/* Cosine, with the same result on every platform. */
static double g_cos(double x) {
    double y[2];
    if ((g_hi(x) & 0x7fffffff) <= 0x3fe921fb) return k_cos(x, 0.0);
    switch (rem_pio2(x, y) & 3) {
        case 0: return k_cos(y[0], y[1]);
        case 1: return -k_sin(y[0], y[1], 1);
        case 2: return -k_cos(y[0], y[1]);
        default: return k_sin(y[0], y[1], 1);
    }
}
#ifdef GFX_ES_CHECKMATH
#include <math.h>
/* Test build: reports when a result differs from the C library's. */
static double chk(const char *f, double x, double a, double b) {
    if (a != b) fprintf(stderr, "MATH MISMATCH %s(%.17g): %.17g vs libm %.17g\n", f, x, a, b);
    return a;
}
static long chk_sin, chk_cos;
/* Test build: g_sin checked against sin(). */
static double g_sin_chk(double x) {
    chk_sin++;
    return chk("sin", x, g_sin(x), sin(x));
}
/* Test build: g_cos checked against cos(). */
static double g_cos_chk(double x) {
    chk_cos++;
    return chk("cos", x, g_cos(x), cos(x));
}
#define g_sin g_sin_chk
#define g_cos g_cos_chk
#endif
/* math.tan (cargando._turn only: the products it gives are rounded to whole pixels) */
static double g_tan(double x) { return g_sin(x) / g_cos(x); }

/* ================================================================== Python helpers */
static int py_round(double x) {             /* round(x): half to even */
    double f = g_floor(x),
           d = x - f;
    if (d > 0.5 || (d == 0.5 && g_fmod(f, 2.0) != 0)) f += 1.0;
    return (int)f;
}
/* Integer division that rounds down, as Python's //. */
static int py_floordiv(int a, int b) {
    int q = a / b;
    if ((a % b) && ((a < 0) != (b < 0))) q--;
    return q;
}
static double py_round15(double x) {        /* round(x, 15): correctly rounded decimal, as Python's dtoa */
    char buf[64];
    snprintf(buf, sizeof buf, "%.15f", x);
    return strtod(buf, 0);
}

/* random.Random(seed) for a small non-negative int seed (init_by_array with one key word) */
typedef struct {
    u32 mt[624];
    int mti;
} PyRand;
/* Starts the random generator from a seed, as Python's random does. */
static void pr_seed(PyRand *r, u32 seed) {
    u32 *mt = r->mt;
    int i, j, k;
    mt[0] = 19650218u;
    for (i = 1; i < 624; i++) mt[i] = 1812433253u * (mt[i - 1] ^ (mt[i - 1] >> 30)) + (u32)i;
    i = 1;
    j = 0;
    for (k = 624; k; k--) {
        mt[i] = (mt[i] ^ ((mt[i - 1] ^ (mt[i - 1] >> 30)) * 1664525u)) + seed + (u32)j;
        i++;
        j++;
        if (i >= 624) {
            mt[0] = mt[623];
            i = 1;
        }
        if (j >= 1) j = 0;
    }
    for (k = 623; k; k--) {
        mt[i] = (mt[i] ^ ((mt[i - 1] ^ (mt[i - 1] >> 30)) * 1566083941u)) - (u32)i;
        i++;
        if (i >= 624) {
            mt[0] = mt[623];
            i = 1;
        }
    }
    mt[0] = 0x80000000u;
    r->mti = 624;
}
/* Next 32 random bits of Python's generator (Mersenne Twister). */
static u32 pr_u32(PyRand *r) {
    u32 y,
        *mt = r->mt;
    if (r->mti >= 624) {
        int kk;
        for (kk = 0; kk < 624; kk++) {
            y = (mt[kk] & 0x80000000u) | (mt[(kk + 1) % 624] & 0x7fffffffu);
            mt[kk] = mt[(kk + 397) % 624] ^ (y >> 1) ^ ((y & 1) ? 0x9908b0dfu : 0);
        }
        r->mti = 0;
    }
    y = mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9d2c5680u;
    y ^= (y << 15) & 0xefc60000u;
    y ^= y >> 18;
    return y;
}
/* Next random number from 0 to 1, as Python's random(). */
static double pr_random(PyRand *r) {
    u32 a = pr_u32(r) >> 5,
        b = pr_u32(r) >> 6;
    return (a * 67108864.0 + b) * (1.0 / 9007199254740992.0);
}
/* Random number between a and b, as Python's uniform(). */
static double pr_uniform(PyRand *r, double a, double b) { return a + (b - a) * pr_random(r); }

/* a CPython set of (int, int) tuples: insertion and iteration order exactly as setobject.c (64-bit hashes) */
typedef struct {
    uint64_t h;
    int x, y, used;
} SetEnt;
typedef struct {
    SetEnt *t;
    uint64_t mask;
    long fill, used;
} PySet;
/* Hash that Python gives the pair (x, y). */
static uint64_t tuple_hash(int x, int y) {
    const uint64_t P1 = 11400714785074694791ull, P2 = 14029467366897019727ull, P5 = 2870177450012600261ull;
    uint64_t acc = P5, lane;
    lane = (uint64_t)(int64_t)(x == -1 ? -2 : x);
    acc += lane * P2;
    acc = (acc << 31) | (acc >> 33);
    acc *= P1;
    lane = (uint64_t)(int64_t)(y == -1 ? -2 : y);
    acc += lane * P2;
    acc = (acc << 31) | (acc >> 33);
    acc *= P1;
    acc += 2 ^ (P5 ^ 3527539ull);
    if (acc == (uint64_t)-1) return 1546275796;
    return acc;
}
/* Creates an empty set that keeps Python's iteration order. */
static void ps_init(PySet *s) {
    s->mask = 7;
    s->t = (SetEnt *)calloc(8, sizeof(SetEnt));
    s->fill = s->used = 0;
    if (!s->t) g_err = 1;
}
/* Frees a set. */
static void ps_free(PySet *s) {
    free(s->t);
    s->t = 0;
}
/* Puts an entry in a table known to have room and no equal entry. */
static void ps_insert_clean(SetEnt *t, uint64_t mask, const SetEnt *e) {
    uint64_t perturb = e->h,
             i = e->h & mask,
             j;
    for (;;) {
        if (!t[i].used) {
            t[i] = *e;
            return;
        }
        if (i + 9 <= mask) for (j = 1; j <= 9; j++) if (!t[i + j].used) {
            t[i + j] = *e;
            return;
        }
        perturb >>= 5;
        i = (i * 5 + 1 + perturb) & mask;
    }
}
/* Moves the set to a bigger table. */
static void ps_resize(PySet *s, long minused) {
    uint64_t n = 8, k;
    SetEnt *old = s->t,
           *nt;
    while (n <= (uint64_t)minused) n <<= 1;
    nt = (SetEnt *)calloc((size_t)n, sizeof(SetEnt));
    if (!nt) {
        g_err = 1;
        return;
    }
    for (k = 0; k <= s->mask; k++) if (old[k].used) ps_insert_clean(nt, n - 1, &old[k]);
    free(old);
    s->t = nt;
    s->mask = n - 1;
}
/* Adds a point whose hash is known. */
static void ps_add_h(PySet *s, int x, int y, uint64_t h) {
    uint64_t mask = s->mask,
             i = h & mask,
             perturb = h,
             k;
    if (g_err) return;
    for (;;) {
        int probes = i + 9 <= mask ? 9 : 0;
        k = i;
        for (;;) {
            SetEnt *e = &s->t[k];
            if (!e->used) {
                e->used = 1;
                e->h = h;
                e->x = x;
                e->y = y;
                s->fill++;
                s->used++;
                if ((uint64_t)s->fill * 5 < mask * 3) return;
                ps_resize(s, s->used > 50000 ? s->used * 2 : s->used * 4);
                return;
            }
            if (e->h == h && e->x == x && e->y == y) return;
            k++;
            if (!probes--) break;
        }
        perturb >>= 5;
        i = (i * 5 + 1 + perturb) & mask;
    }
}
/* Adds a point to the set. */
static void ps_add(PySet *s, int x, int y) { ps_add_h(s, x, y, tuple_hash(x, y)); }
static void ps_merge(PySet *s, const PySet *o) {      /* s |= o (s not empty) */
    uint64_t k;
    if (!o->used) return;
    if ((uint64_t)(s->fill + o->used) * 5 >= s->mask * 3) ps_resize(s, (s->used + o->used) * 2);
    for (k = 0; k <= o->mask && !g_err; k++) if (o->t[k].used) ps_add_h(s, o->t[k].x, o->t[k].y, o->t[k].h);
}

/* ================================================================== images (mode "L") and Pillow operations */
typedef struct {
    int w, h;
    u8 *p;
} Img;
/* Creates an empty 8-bit image. */
static Img img_new(int w, int h) {
    Img im;
    im.w = w;
    im.h = h;
    im.p = (w > 0 && h > 0) ? (u8 *)calloc((size_t)w * h, 1) : 0;
    if (!im.p) {
        g_err = 1;
        im.w = im.h = 0;
    }
    return im;
}
/* Frees an image. */
static void img_free(Img *im) {
    free(im->p);
    im->p = 0;
}
#define PIX(im, x, y) ((im)->p[(size_t)(y) * (im)->w + (x)])

/* ---- Draw.c */
static u8 g_ink = 255;      /* the fill= of the drawing calls (255 everywhere but the square cuts, which draw 0) */
static void hline8(Img *im, int x0, int y0, int x1) {
    if (y0 >= 0 && y0 < im->h) {
        if (x0 < 0) x0 = 0;
        else if (x0 >= im->w) return;
        if (x1 < 0) return;
        else if (x1 >= im->w) x1 = im->w - 1;
        if (x0 <= x1) memset(&PIX(im, x0, y0), g_ink, (size_t)(x1 - x0 + 1));
    }
}
/* Fills a rectangle, as Pillow's ImageDraw does. */
static void draw_rectangle(Img *im, double fx0, double fy0, double fx1, double fy1) {
    int x0 = (int)fx0,
        y0 = (int)fy0,
        x1 = (int)fx1,
        y1 = (int)fy1,
        y,
        tmp;
    if (fx1 < fx0 || fy1 < fy0) {
        g_err = 1;
        return;
    }
    if (y0 > y1) {
        tmp = y0;
        y0 = y1;
        y1 = tmp;
    }
    if (y0 < 0) y0 = 0;
    else if (y0 >= im->h) return;
    if (y1 < 0) return;
    else if (y1 > im->h) y1 = im->h;
    for (y = y0; y <= y1; y++) hline8(im, x0, y, x1);
}

typedef struct {
    int32_t a, b, cx, cy, ex, ey;
    int64_t a2, b2, a2b2;
    int8_t finished;
} quarter_state;
/* Starts drawing a quarter of an ellipse. */
static void quarter_init(quarter_state *s, int32_t a, int32_t b) {
    if (a < 0 || b < 0) s->finished = 1;
    else {
        s->a = a;
        s->b = b;
        s->cx = a;
        s->cy = b % 2;
        s->ex = a % 2;
        s->ey = b;
        s->a2 = (int64_t)a * a;
        s->b2 = (int64_t)b * b;
        s->a2b2 = s->a2 * s->b2;
        s->finished = 0;
    }
}
/* How far a point is from the ellipse. */
static int64_t quarter_delta(quarter_state *s, int64_t x, int64_t y) {
    int64_t v = s->a2 * y * y + s->b2 * x * x - s->a2b2;
    return v < 0 ? -v : v;
}
/* Next point of the quarter; -1 at the end. */
static int8_t quarter_next(quarter_state *s, int32_t *ret_x, int32_t *ret_y) {
    if (s->finished) return -1;
    *ret_x = s->cx;
    *ret_y = s->cy;
    if (s->cx == s->ex && s->cy == s->ey) s->finished = 1;
    else {
        int32_t nx = s->cx,
                ny = s->cy + 2;
        int64_t ndelta = quarter_delta(s, nx, ny);
        if (nx > 1) {
            int64_t newdelta = quarter_delta(s, s->cx - 2, s->cy + 2);
            if (ndelta > newdelta) {
                nx = s->cx - 2;
                ny = s->cy + 2;
                ndelta = newdelta;
            }
            newdelta = quarter_delta(s, s->cx - 2, s->cy);
            if (ndelta > newdelta) {
                nx = s->cx - 2;
                ny = s->cy;
            }
        }
        s->cx = nx;
        s->cy = ny;
    }
    return 0;
}
typedef struct {
    quarter_state st_o, st_i;
    int32_t py, pl, pr, cy[4], cl[4], cr[4];
    int8_t bufcnt, finished, leftmost;
} ellipse_state;
/* Starts drawing an ellipse row by row. */
static void ellipse_init(ellipse_state *s, int32_t a, int32_t b, int32_t w) {
    s->bufcnt = 0;
    s->leftmost = a % 2;
    quarter_init(&s->st_o, a, b);
    if (w < 1 || quarter_next(&s->st_o, &s->pr, &s->py) == -1) s->finished = 1;
    else {
        s->finished = 0;
        quarter_init(&s->st_i, a - 2 * (w - 1), b - 2 * (w - 1));
        s->pl = s->leftmost;
    }
}
/* Next horizontal line of the ellipse; -1 at the end. */
static int8_t ellipse_next(ellipse_state *s, int32_t *ret_x0, int32_t *ret_y, int32_t *ret_x1) {
    if (s->bufcnt == 0) {
        int32_t y, l, r, cx = 0, cy = 0;
        int8_t next_ret;
        if (s->finished) return -1;
        y = s->py;
        l = s->pl;
        r = s->pr;
        while ((next_ret = quarter_next(&s->st_o, &cx, &cy)) != -1 && cy <= y) {}
        if (next_ret == -1) s->finished = 1;
        else {
            s->pr = cx;
            s->py = cy;
        }
        while ((next_ret = quarter_next(&s->st_i, &cx, &cy)) != -1 && cy <= y) l = cx;
        s->pl = next_ret == -1 ? s->leftmost : cx;
        if ((l > 0 || l < r) && y > 0) {
            s->cl[s->bufcnt] = l == 0 ? 2 : l;
            s->cy[s->bufcnt] = y;
            s->cr[s->bufcnt] = r;
            ++s->bufcnt;
        }
        if (y > 0) {
            s->cl[s->bufcnt] = -r;
            s->cy[s->bufcnt] = y;
            s->cr[s->bufcnt] = -l;
            ++s->bufcnt;
        }
        if (l > 0 || l < r) {
            s->cl[s->bufcnt] = l == 0 ? 2 : l;
            s->cy[s->bufcnt] = -y;
            s->cr[s->bufcnt] = r;
            ++s->bufcnt;
        }
        s->cl[s->bufcnt] = -r;
        s->cy[s->bufcnt] = -y;
        s->cr[s->bufcnt] = -l;
        ++s->bufcnt;
    }
    --s->bufcnt;
    *ret_x0 = s->cl[s->bufcnt];
    *ret_y = s->cy[s->bufcnt];
    *ret_x1 = s->cr[s->bufcnt];
    return 0;
}
/* ImageDraw.ellipse(xy, fill) */
static void draw_ellipse(Img *im, double fx0, double fy0, double fx1, double fy1) {
    int x0 = (int)fx0,
        y0 = (int)fy0,
        x1 = (int)fx1,
        y1 = (int)fy1,
        a = x1 - x0,
        b = y1 - y0;
    ellipse_state st;
    int32_t X0, Y, X1;
    if (fx1 < fx0 || fy1 < fy0) {
        g_err = 1;
        return;
    }
    if (a < 0 || b < 0) return;
    ellipse_init(&st, a, b, a + b);
    while (ellipse_next(&st, &X0, &Y, &X1) != -1) hline8(im, x0 + (X0 + a) / 2, y0 + (Y + b) / 2, x0 + (X1 + a) / 2);
}
/* half-plane clip of a segment (clip_tree_do_clip, CT_CLIP): 0 = empty */
static int clip_half(double A, double B, double C, int32_t y, int32_t *px0, int32_t *px1) {
    double eps = 1e-9;
    int32_t x0 = *px0,
            x1 = *px1;
    if (g_fabs(A) < eps) {
        if (B * y + C < -eps) {
            x0 = 1;
            x1 = 0;
        }
    } else {
        double ix = -(B * y + C) / A;
        if (A * x0 + B * y + C < eps) x0 = (int32_t)g_lround(g_fmax(x0, ix));
        if (A * x1 + B * y + C < eps) x1 = (int32_t)g_lround(g_fmin(x1, ix));
    }
    *px0 = x0;
    *px1 = x1;
    return x0 <= x1;
}
/* Brings an arc's start and end angles into one turn. */
static void normalize_angles(float *al, float *ar) {
    if (*ar - *al >= 360) {
        *al = 0;
        *ar = 360;
    } else {
        *al = g_fmod(*al < 0 ? 360 - (g_fmod(-*al, 360)) : *al, 360);
        *ar = *al + g_fmod(*ar < *al ? 360 - g_fmod(*al - *ar, 360) : *ar - *al, 360);
    }
}
/* ImageDraw pieslice, fill only (ImagingDrawPieslice + pie_init; the clip tree of a < 180 degree pie is an AND of its
   half-planes, so each ellipse segment is cut to their intersection) */
static void draw_pieslice(Img *im, double fx0, double fy0, double fx1, double fy1, float start, float end) {
    int x0 = (int)fx0,
        y0 = (int)fy0,
        x1 = (int)fx1,
        y1 = (int)fy1,
        a,
        b;
    double xl, xr, yl, yr, cl[3][3];
    int nc = 2, i;
    ellipse_state st;
    int32_t X0, Y, X1;
    if (fx1 < fx0 || fy1 < fy0) {
        g_err = 1;
        return;
    }
    normalize_angles(&start, &end);
    if (start + 360 == end) {
        draw_ellipse(im, x0, y0, x1, y1);
        return;
    }
    if (start == end) return;
    a = x1 - x0;
    b = y1 - y0;
    if (a < 0 || b < 0) return;
    /* (an OR tree: not used by gfx_es) */
    if (!(end - start < 180)) {
        g_err = 1;
        return;
    }
    ellipse_init(&st, a, b, x1 + y1 - x0 - y0);
    xl = a * g_cos(start * M_PI / 180.0);
    xr = a * g_cos(end * M_PI / 180.0);
    yl = b * g_sin(start * M_PI / 180.0);
    yr = b * g_sin(end * M_PI / 180.0);
    cl[0][0] = -yl;
    cl[0][1] = xl;
    cl[0][2] = 0;
    cl[1][0] = yr;
    cl[1][1] = -xr;
    cl[1][2] = 0;
    if (end - start < 90) {
        cl[2][0] = (xl + xr) / 2.0;
        cl[2][1] = (yl + yr) / 2.0;
        cl[2][2] = 0;
        nc = 3;
    }
    while (ellipse_next(&st, &X0, &Y, &X1) >= 0) {
        int32_t lo = X0, hi = X1, ok = 1;
        for (i = 0; i < nc && ok; i++) {
            int32_t s0 = X0, s1 = X1;
            if (!clip_half(cl[i][0], cl[i][1], cl[i][2], Y, &s0, &s1)) ok = 0;
            else {
                if (s0 > lo) lo = s0;
                if (s1 < hi) hi = s1;
            }
        }
        if (ok && lo <= hi) hline8(im, x0 + (lo + a) / 2, y0 + (Y + b) / 2, x0 + (hi + a) / 2);
    }
}
/* ImageDraw.rounded_rectangle(xy, radius, fill) (all corners) */
static void draw_rounded_rectangle(Img *im, double fx0, double fy0, double fx1, double fy1, double radius) {
    double d = fx1 - fx0,
           dd;
    int x0, y0, x1, y1, full_x, full_y, r;
    if (fx1 < fx0 || fy1 < fy0) {
        g_err = 1;
        return;
    }
    if (fy1 - fy0 < d) d = fy1 - fy0;
    if (radius * 2 < d) d = radius * 2;
    x0 = py_round(fx0);
    y0 = py_round(fy0);
    x1 = py_round(fx1);
    y1 = py_round(fy1);
    full_x = d >= x1 - x0 - 1;
    if (full_x) d = x1 - x0;
    full_y = d >= y1 - y0 - 1;
    if (full_y) d = y1 - y0;
    if (full_x && full_y) {
        draw_ellipse(im, fx0, fy0, fx1, fy1);
        return;
    }
    if (d == 0) {
        draw_rectangle(im, fx0, fy0, fx1, fy1);
        return;
    }
    r = (int)g_floor(d / 2);
    dd = d;
    if (full_x) {
        draw_pieslice(im, x0, y0, x0 + dd, y0 + dd, 180, 360);
        draw_pieslice(im, x0, y1 - dd, x0 + dd, y1, 0, 180);
    } else if (full_y) {
        draw_pieslice(im, x0, y0, x0 + dd, y0 + dd, 90, 270);
        draw_pieslice(im, x1 - dd, y0, x1, y0 + dd, 270, 90);
    } else {
        draw_pieslice(im, x0, y0, x0 + dd, y0 + dd, 180, 270);
        draw_pieslice(im, x1 - dd, y0, x1, y0 + dd, 270, 360);
        draw_pieslice(im, x1 - dd, y1 - dd, x1, y1, 0, 90);
        draw_pieslice(im, x0, y1 - dd, x0 + dd, y1, 90, 180);
    }
    if (full_x) draw_rectangle(im, x0, y0 + r + 1, x1, y1 - r - 1);
    else if (x1 - r - 1 >= x0 + r + 1) draw_rectangle(im, x0 + r + 1, y0, x1 - r - 1, y1);
    if (!full_x && !full_y) {
        draw_rectangle(im, x0, y0 + r + 1, x0 + r, y1 - (r + 1));
        draw_rectangle(im, x1 - r, y0 + r + 1, x1, y1 - (r + 1));
    }
}
/* ImageDraw.polygon(xy, fill): ImagingDrawPolygon + polygon_generic (8-bit, no alpha) */
typedef struct {
    int d, x0, y0, xmin, ymin, xmax, ymax;
    float dx;
} Edge;
/* qsort order for floats. */
static int x_cmp(const void *a, const void *b) {
    float diff = *((const float *)a) - *((const float *)b);
    return diff < 0 ? -1 : diff > 0 ? 1 : 0;
}
#define ROUND_UP(f) ((int)((f) >= 0.0 ? g_floor((f) + 0.5F) : -g_floor(g_fabs(f) + 0.5F)))
#define ROUND_DOWN(f) ((int)((f) >= 0.0 ? g_ceil((f) - 0.5F) : -g_ceil(g_fabs(f) - 0.5F)))
/* Fills in one edge of a polygon. */
static void add_edge(Edge *e, int x0, int y0, int x1, int y1) {
    if (x0 <= x1) e->xmin = x0, e->xmax = x1;
    else e->xmin = x1, e->xmax = x0;
    if (y0 <= y1) e->ymin = y0, e->ymax = y1;
    else e->ymin = y1, e->ymax = y0;
    if (y0 == y1) {
        e->d = 0;
        e->dx = 0.0;
    } else {
        e->dx = ((float)(x1 - x0)) / (y1 - y0);
        e->d = y0 == e->ymin ? 1 : -1;
    }
    e->x0 = x0;
    e->y0 = y0;
}
/* Fills a polygon from its edges, as Pillow does. */
static void polygon_generic(Img *im, int n, Edge *e) {
    Edge **edge_table;
    float *xx, adjacent_line_x, adjacent_line_x_other_edge;
    int edge_count = 0,
        ymin = im->h - 1,
        ymax = 0,
        i,
        j,
        k;
    if (n <= 0) return;
    edge_table = (Edge **)calloc((size_t)n, sizeof(Edge *));
    if (!edge_table) {
        g_err = 1;
        return;
    }
    for (i = 0; i < n; i++) {
        if (ymin > e[i].ymin) ymin = e[i].ymin;
        if (ymax < e[i].ymax) ymax = e[i].ymax;
        if (e[i].ymin == e[i].ymax) {
            hline8(im, e[i].xmin, e[i].ymin, e[i].xmax);
            continue;
        }
        edge_table[edge_count++] = e + i;
    }
    if (ymin < 0) ymin = 0;
    if (ymax > im->h) ymax = im->h;
    xx = (float *)calloc((size_t)edge_count * 2 + 1, sizeof(float));
    if (!xx) {
        free(edge_table);
        g_err = 1;
        return;
    }
    for (; ymin <= ymax; ymin++) {
        j = 0;
        for (i = 0; i < edge_count; i++) {
            Edge *current = edge_table[i];
            if (ymin >= current->ymin && ymin <= current->ymax) {
                xx[j++] = (ymin - current->y0) * current->dx + current->x0;
                if (ymin == current->ymax && ymin < ymax) {
                    xx[j] = xx[j - 1];
                    j++;
                } else if ((ymin == current->ymin || ymin == current->ymax) && current->dx != 0) {
                    for (k = 0; k < i; k++) {
                        Edge *other_edge = edge_table[k];
                        if ((ymin != other_edge->ymin && ymin != other_edge->ymax) || other_edge->dx == 0) continue;
                        if (g_roundf(xx[j - 1])
                            == g_roundf((ymin - other_edge->y0) * other_edge->dx + other_edge->x0)) {
                            int offset = ymin == current->ymax ? -1 : 1;
                            adjacent_line_x = (ymin + offset - current->y0) * current->dx + current->x0;
                            if (ymin + offset >= other_edge->ymin && ymin + offset <= other_edge->ymax) {
                                adjacent_line_x_other_edge
                                    = (ymin + offset - other_edge->y0) * other_edge->dx + other_edge->x0;
                                if (xx[j - 1] > adjacent_line_x + 1 && xx[j - 1] > adjacent_line_x_other_edge + 1)
                                    xx[j - 1] = g_roundf(g_fmax(adjacent_line_x, adjacent_line_x_other_edge)) + 1;
                                else if (xx[j - 1] < adjacent_line_x - 1 && xx[j - 1] < adjacent_line_x_other_edge - 1)
                                    xx[j - 1] = g_roundf(g_fmin(adjacent_line_x, adjacent_line_x_other_edge)) - 1;
                                break;
                            }
                        }
                    }
                }
            }
        }
        qsort(xx, (size_t)j, sizeof(float), x_cmp);
        for (i = 1; i < j; i += 2) hline8(im, ROUND_UP(xx[i - 1]), ymin, ROUND_DOWN(xx[i]));
    }
    free(xx);
    free(edge_table);
}
/* Fills a polygon given its points. */
static void draw_polygon(Img *im, int count, const double *fxy) {
    int *xy, i, n, x0, y0, x1, y1;
    Edge *e;
    if (count < 2) {
        g_err = 1;
        return;
    }
    xy = (int *)calloc((size_t)count, 2 * sizeof(int));
    e = (Edge *)calloc((size_t)count, sizeof(Edge));
    if (!xy || !e) {
        free(xy);
        free(e);
        g_err = 1;
        return;
    }
    for (i = 0; i < 2 * count; i++) xy[i] = (int)fxy[i];
    for (i = n = 0; i < count - 1; i++) {
        x0 = xy[i * 2];
        y0 = xy[i * 2 + 1];
        x1 = xy[i * 2 + 2];
        y1 = xy[i * 2 + 3];
        if (y0 == y1 && i != 0 && y0 == xy[i * 2 - 1]) {
            Edge *last_e = &e[n - 1];
            if (x1 > x0 && x0 > xy[i * 2 - 2]) {
                last_e->xmax = x1;
                continue;
            } else if (x1 < x0 && x0 < xy[i * 2 - 2]) {
                last_e->xmin = x1;
                continue;
            }
        }
        add_edge(&e[n++], x0, y0, x1, y1);
    }
    if (xy[i * 2] != xy[0] || xy[i * 2 + 1] != xy[1]) add_edge(&e[n++], xy[i * 2], xy[i * 2 + 1], xy[0], xy[1]);
    polygon_generic(im, n, e);
    free(e);
    free(xy);
}

/* ---- Geometry.c: Image.transform(size, AFFINE, a, BICUBIC) (fill black outside) */
#define XCLIP(im, x) (((x) < 0) ? 0 : ((x) < (im)->w) ? (x) : (im)->w - 1)
#define YCLIP(im, y) (((y) < 0) ? 0 : ((y) < (im)->h) ? (y) : (im)->h - 1)
#define FLOORI(v) ((v) < 0.0 ? ((int)g_floor(v)) : ((int)(v)))
#define BICUBIC(v, v1, v2, v3, v4, d)                \
    {                                                \
        double p1 = v2;                              \
        double p2 = -v1 + v3;                        \
        double p3 = 2 * (v1 - v2) + v3 - v4;         \
        double p4 = -v1 + v2 - v3 + v4;              \
        v = p1 + (d) * (p2 + (d) * (p3 + (d) * p4)); \
    }
/* Reads an image at a fractional position with bicubic filtering. */
static int bicubic_filter8(u8 *out, const Img *im, double xin, double yin) {
    int x, y, x0, x1, x2, x3;
    double v1, v2, v3, v4, dx, dy;
    const u8 *in;
    if (xin < 0.0 || xin >= im->w || yin < 0.0 || yin >= im->h) return 0;
    xin -= 0.5;
    yin -= 0.5;
    x = FLOORI(xin);
    y = FLOORI(yin);
    dx = xin - x;
    dy = yin - y;
    x--;
    y--;
    in = im->p + (size_t)YCLIP(im, y) * im->w;
    x0 = XCLIP(im, x + 0);
    x1 = XCLIP(im, x + 1);
    x2 = XCLIP(im, x + 2);
    x3 = XCLIP(im, x + 3);
    BICUBIC(v1, in[x0], in[x1], in[x2], in[x3], dx);
    if (y + 1 >= 0 && y + 1 < im->h) {
        in = im->p + (size_t)(y + 1) * im->w;
        BICUBIC(v2, in[x0], in[x1], in[x2], in[x3], dx);
    } else v2 = v1;
    if (y + 2 >= 0 && y + 2 < im->h) {
        in = im->p + (size_t)(y + 2) * im->w;
        BICUBIC(v3, in[x0], in[x1], in[x2], in[x3], dx);
    } else v3 = v2;
    if (y + 3 >= 0 && y + 3 < im->h) {
        in = im->p + (size_t)(y + 3) * im->w;
        BICUBIC(v4, in[x0], in[x1], in[x2], in[x3], dx);
    } else v4 = v3;
    BICUBIC(v1, v1, v2, v3, v4, dy);
    out[0] = v1 <= 0.0 ? 0 : v1 >= 255.0 ? 255 : (u8)v1;
    return 1;
}
/* Rotates, scales or skews an image, as Pillow's Image.transform. */
static Img transform_affine(const Img *in, int w, int h, const double a[6]) {
    Img out = img_new(w, h);
    int x, y;
    if (g_err) return out;
    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++) {
            double xin = x + 0.5,
                   yin = y + 0.5;
            double xx = a[0] * xin + a[1] * yin + a[2],
                   yy = a[3] * xin + a[4] * yin + a[5];
            if (!bicubic_filter8(&PIX(&out, x, y), in, xx, yy)) PIX(&out, x, y) = 0;
        }
    return out;
}
/* Image.rotate(angle, BICUBIC, expand=True) */
static Img rotate_expand(const Img *in, double angle) {
    int w = in->w,
        h = in->h,
        nw,
        nh,
        i;
    double m[6],
           cx = w / 2.0,
           cy = h / 2.0,
           xx[4],
           yy[4],
           mnx,
           mxx,
           mny,
           mxy;
    static const int cxs[4] = {0, 1, 1, 0},
                     cys[4] = {0, 0, 1, 1};
    angle = g_fmod(angle, 360.0);
    if (angle < 0) angle += 360.0;
    /* (transpose paths: unused) */
    if (angle == 0 || angle == 90 || angle == 180 || angle == 270) {
        Img e = {0, 0, 0};
        g_err = 1;
        return e;
    }
    angle = -(angle * (M_PI / 180.0));
    m[0] = py_round15(g_cos(angle));
    m[1] = py_round15(g_sin(angle));
    m[2] = 0.0;
    m[3] = py_round15(-g_sin(angle));
    m[4] = py_round15(g_cos(angle));
    m[5] = 0.0;
    {
        double x = -cx - 0,
               y = -cy - 0,
               t2 = m[0] * x + m[1] * y + m[2],
               t5 = m[3] * x + m[4] * y + m[5];
        m[2] = t2;
        m[5] = t5;
    }
    m[2] += cx;
    m[5] += cy;
    for (i = 0; i < 4; i++) {
        double x = cxs[i] * w,
               y = cys[i] * h;
        xx[i] = m[0] * x + m[1] * y + m[2];
        yy[i] = m[3] * x + m[4] * y + m[5];
    }
    mnx = mxx = xx[0];
    mny = mxy = yy[0];
    for (i = 1; i < 4; i++) {
        if (xx[i] < mnx) mnx = xx[i];
        if (xx[i] > mxx) mxx = xx[i];
        if (yy[i] < mny) mny = yy[i];
        if (yy[i] > mxy) mxy = yy[i];
    }
    nw = (int)g_ceil(mxx) - (int)g_floor(mnx);
    nh = (int)g_ceil(mxy) - (int)g_floor(mny);
    {
        double x = -(nw - w) / 2.0,
               y = -(nh - h) / 2.0,
               t2 = m[0] * x + m[1] * y + m[2],
               t5 = m[3] * x + m[4] * y + m[5];
        m[2] = t2;
        m[5] = t5;
    }
    return transform_affine(in, nw, nh, m);
}

/* ---- Resample.c: Image.resize(size, BOX) */
#define PRECISION_BITS (32 - 8 - 2)
/* Turns a fixed-point sum into a 0-255 value. */
static u8 clip8(int in) {
    int v = in >> PRECISION_BITS;
    return v < 0 ? 0 : v > 255 ? 255 : (u8)v;
}
/* Box resampling filter. */
static double box_filter(double x) { return (x > -0.5 && x <= 0.5) ? 1.0 : 0.0; }
/* Precomputes the source range and weights of every output pixel of a resize. */
static int precompute_coeffs(int inSize, float in0, float in1, int outSize, int **boundsp, int **kkp) {
    double support, scale, filterscale, *kk, *k, inv_filterscale;
    int xx, x, ksize, xmin, xmax, *bounds, *ik;
    filterscale = scale = (double)(in1 - in0) / outSize;
    if (filterscale < 1.0) filterscale = 1.0;
    support = 0.5 * filterscale;
    ksize = (int)g_ceil(support) * 2 + 1;
    kk = (double *)malloc((size_t)outSize * ksize * sizeof(double));
    bounds = (int *)malloc((size_t)outSize * 2 * sizeof(int));
    ik = (int *)malloc((size_t)outSize * ksize * sizeof(int));
    if (!kk || !bounds || !ik) {
        free(kk);
        free(bounds);
        free(ik);
        g_err = 1;
        return 0;
    }
    inv_filterscale = 1.0 / filterscale;
    for (xx = 0; xx < outSize; xx++) {
        double center = in0 + (xx + 0.5) * scale,
               ww = 0.0;
        xmin = (int)(center - support + 0.5);
        if (xmin < 0) xmin = 0;
        xmax = (int)(center + support + 0.5);
        if (xmax > inSize) xmax = inSize;
        xmax -= xmin;
        k = &kk[xx * ksize];
        for (x = 0; x < xmax; x++) {
            double w = box_filter((x + xmin - center + 0.5) * inv_filterscale);
            k[x] = w;
            ww += w;
        }
        if (ww != 0.0) for (x = 0; x < xmax; x++) k[x] /= ww;
        for (; x < ksize; x++) k[x] = 0;
        bounds[xx * 2 + 0] = xmin;
        bounds[xx * 2 + 1] = xmax;
    }
    for (x = 0; x < outSize * ksize; x++)       /* normalize_coeffs_8bpc */
        ik[x] = kk[x] < 0 ? (int)(-0.5 + kk[x] * (1 << PRECISION_BITS)) : (int)(0.5 + kk[x] * (1 << PRECISION_BITS));
    free(kk);
    *boundsp = bounds;
    *kkp = ik;
    return ksize;
}
/* Shrinks an image by averaging, as Pillow's BOX resize. */
static Img resize_box(const Img *in, int xsize, int ysize) {
    float box[4];
    int need_h, need_v, ybox_first, ybox_last, ksv, ksh, *bv, *kv, *bh, *kh, i, xx, yy, x, y;
    Img tmp = {0, 0, 0},
        out = {0, 0, 0};
    const Img *src = in;
    if (g_err) return out;
    if (xsize == in->w && ysize == in->h) {
        out = img_new(xsize, ysize);
        if (!g_err) memcpy(out.p, in->p, (size_t)xsize * ysize);
        return out;
    }
    box[0] = 0;
    box[1] = 0;
    box[2] = (float)in->w;
    box[3] = (float)in->h;
    need_h = xsize != in->w || box[0] || box[2] != xsize;
    need_v = ysize != in->h || box[1] || box[3] != ysize;
    ksv = precompute_coeffs(in->h, box[1], box[3], ysize, &bv, &kv);
    if (!ksv) return out;
    ybox_first = bv[0];
    ybox_last = bv[ysize * 2 - 2] + bv[ysize * 2 - 1];
    if (need_h) {
        ksh = precompute_coeffs(in->w, box[0], box[2], xsize, &bh, &kh);
        if (!ksh) {
            free(bv);
            free(kv);
            return out;
        }
        for (i = 0; i < ysize; i++) bv[i * 2] -= ybox_first;
        tmp = img_new(xsize, ybox_last - ybox_first);
        if (!g_err)
            for (yy = 0; yy < tmp.h; yy++) {
                const u8 *lineIn = in->p + (size_t)(yy + ybox_first) * in->w;
                for (xx = 0; xx < xsize; xx++) {
                    int xmin = bh[xx * 2],
                        xmax = bh[xx * 2 + 1],
                        *k = &kh[xx * ksh],
                        ss0 = 1 << (PRECISION_BITS - 1);
                    for (x = 0; x < xmax; x++) ss0 += lineIn[x + xmin] * k[x];
                    PIX(&tmp, xx, yy) = clip8(ss0);
                }
            }
        free(bh);
        free(kh);
        if (g_err) {
            free(bv);
            free(kv);
            img_free(&tmp);
            return out;
        }
        src = &tmp;
    }
    if (need_v) {
        out = img_new(src->w, ysize);
        if (!g_err)
            for (yy = 0; yy < ysize; yy++) {
                int *k = &kv[yy * ksv],
                    ymin = bv[yy * 2],
                    ymax = bv[yy * 2 + 1];
                for (xx = 0; xx < src->w; xx++) {
                    int ss0 = 1 << (PRECISION_BITS - 1);
                    for (y = 0; y < ymax; y++) ss0 += src->p[(size_t)(y + ymin) * src->w + xx] * k[y];
                    PIX(&out, xx, yy) = clip8(ss0);
                }
            }
        img_free(&tmp);
    } else out = tmp;
    free(bv);
    free(kv);
    return out;
}

/* ---- BoxBlur.c: ImageFilter.GaussianBlur(radius) (3 box passes each way) */
static void line_box_blur8(u8 *lineOut, const u8 *lineIn, int lastx, int radius, int edgeA, int edgeB, u32 ww, u32 fw) {
    int x;
    u32 acc, bulk;
#define MOVE_ACC(acc, subtract, add) acc += lineIn[add] - lineIn[subtract];
#define ADD_FAR(bulk, acc, left, right) bulk = (acc * ww) + (lineIn[left] + lineIn[right]) * fw;
#define SAVE(x, bulk) lineOut[x] = (u8)((bulk + (1 << 23)) >> 24)
    acc = lineIn[0] * (radius + 1);
    for (x = 0; x < edgeA - 1; x++) acc += lineIn[x];
    acc += lineIn[lastx] * (radius - edgeA + 1);
    if (edgeA <= edgeB) {
        for (x = 0; x < edgeA; x++) {
            MOVE_ACC(acc, 0, x + radius);
            ADD_FAR(bulk, acc, 0, x + radius + 1);
            SAVE(x, bulk);
        }
        for (x = edgeA; x < edgeB; x++) {
            MOVE_ACC(acc, x - radius - 1, x + radius);
            ADD_FAR(bulk, acc, x - radius - 1, x + radius + 1);
            SAVE(x, bulk);
        }
        for (x = edgeB; x <= lastx; x++) {
            MOVE_ACC(acc, x - radius - 1, lastx);
            ADD_FAR(bulk, acc, x - radius - 1, lastx);
            SAVE(x, bulk);
        }
    } else {
        for (x = 0; x < edgeB; x++) {
            MOVE_ACC(acc, 0, x + radius);
            ADD_FAR(bulk, acc, 0, x + radius + 1);
            SAVE(x, bulk);
        }
        for (x = edgeB; x < edgeA; x++) {
            MOVE_ACC(acc, 0, lastx);
            ADD_FAR(bulk, acc, 0, lastx);
            SAVE(x, bulk);
        }
        for (x = edgeA; x <= lastx; x++) {
            MOVE_ACC(acc, x - radius - 1, lastx);
            ADD_FAR(bulk, acc, x - radius - 1, lastx);
            SAVE(x, bulk);
        }
    }
#undef MOVE_ACC
#undef ADD_FAR
#undef SAVE
}
static void horizontal_box_blur(Img *im, float floatRadius) {     /* in place, row by row */
    int y,
        radius = (int)floatRadius;
    u32 ww = (u32)((u32)(1 << 24) / (floatRadius * 2 + 1));
    u32 fw = ((1 << 24) - (radius * 2 + 1) * ww) / 2;
    int edgeA = radius + 1 < im->w ? radius + 1 : im->w;
    int edgeB = im->w - radius - 1 > 0 ? im->w - radius - 1 : 0;
    u8 *line = (u8 *)malloc((size_t)im->w);
    if (!line) {
        g_err = 1;
        return;
    }
    for (y = 0; y < im->h; y++) {
        line_box_blur8(line, im->p + (size_t)y * im->w, im->w - 1, radius, edgeA, edgeB, ww, fw);
        memcpy(im->p + (size_t)y * im->w, line, (size_t)im->w);
    }
    free(line);
}
/* Radius of the box blur that, repeated, imitates a Gaussian blur. */
static float gaussian_blur_radius(float radius, int passes) {
    float sigma2, L, l, a;
    sigma2 = radius * radius / passes;
    L = g_sqrt(12.0 * sigma2 + 1.0);
    l = g_floor((L - 1.0) / 2.0);
    a = (2 * l + 1) * (l * (l + 1) - 3 * sigma2);
    a /= 6 * (sigma2 - (l + 1) * (l + 1));
    return l + a;
}
/* Swaps an image's rows and columns. */
static Img transpose(const Img *in) {
    Img out = img_new(in->h, in->w);
    int x, y;
    if (!g_err) for (y = 0; y < in->h; y++) for (x = 0; x < in->w; x++) PIX(&out, y, x) = PIX(in, x, y);
    return out;
}
/* Blurs an image, as Pillow's GaussianBlur. */
static Img gaussian_blur(const Img *in, float radius) {
    float r = gaussian_blur_radius(radius, 3);
    Img out = img_new(in->w, in->h),
        t;
    int i;
    if (g_err) return out;
    memcpy(out.p, in->p, (size_t)in->w * in->h);
    if (r != 0) {
        for (i = 0; i < 3; i++) horizontal_box_blur(&out, r);
        t = transpose(&out);
        if (g_err) return out;
        for (i = 0; i < 3; i++) horizontal_box_blur(&t, r);
        img_free(&out);
        out = transpose(&t);
        img_free(&t);
    }
    return out;
}

/* ================================================================== sparse 2D maps (Python dicts / sets of points) */
#define MAPN 320
#define MOFF 32                                   /* coordinates -32 .. 287 */
typedef struct { signed char v[MAPN * MAPN]; } Map;
/* Creates an empty pixel map (positions with a colour number, or none). */
static Map *map_new(void) {
    Map *m = (Map *)malloc(sizeof(Map));
    if (!m) {
        g_err = 1;
        return 0;
    }
    memset(m->v, -1, sizeof m->v);
    return m;
}
/* Colour number at a position; -1 when empty. */
static int mget(const Map *m, int x, int y) {
    x += MOFF;
    y += MOFF;
    if (!m || x < 0 || y < 0 || x >= MAPN || y >= MAPN) return -1;
    return m->v[y * MAPN + x];
}
/* Sets the colour number at a position. */
static void mset(Map *m, int x, int y, int v) {
    x += MOFF;
    y += MOFF;
    if (!m || x < 0 || y < 0 || x >= MAPN || y >= MAPN) {
        g_err = 1;
        return;
    }
    m->v[y * MAPN + x] = (signed char)v;
}
/* Tells whether a position has a pixel. */
static int mhas(const Map *m, int x, int y) { return mget(m, x, y) >= 0; }
#define MFOR(m, x, y) for (y = -MOFF; y < MAPN - MOFF; y++) for (x = -MOFF; x < MAPN - MOFF; x++) if (mhas(m, x, y))
static int mbbox(const Map *m, int *x0, int *y0, int *x1, int *y1) {     /* -> count; min / max coordinates */
    int x, y, n = 0;
    *x0 = *y0 = 1 << 20;
    *x1 = *y1 = -(1 << 20);
    MFOR(m, x, y) {
        n++;
        if (x < *x0) *x0 = x;
        if (x > *x1) *x1 = x;
        if (y < *y0) *y0 = y;
        if (y > *y1) *y1 = y;
    }
    if (!n) g_err = 1;                            /* (min() / max() of an empty sequence) */
    return n;
}
/* Copies a map moved by dx, dy. */
static Map *map_shift(const Map *m, int dx, int dy) {
    Map *o = map_new();
    int x, y;
    if (o) MFOR(m, x, y) mset(o, x + dx, y + dy, mget(m, x, y));
    return o;
}
/* Counts the neighbours (up, down, left, right) that have a pixel. */
static int n4(const Map *m, int x, int y) {
    return mhas(m, x + 1, y) + mhas(m, x - 1, y) + mhas(m, x, y + 1) + mhas(m, x, y - 1);
}
/* Frees a map and clears the pointer. */
static void map_free(Map **m) {
    free(*m);
    *m = 0;
}

/* ================================================================== CARGAR / GUARDAR (cargar_guardar.py) */
static const int CG_BAND[16] = {0, 0, 9, 9, 9, 7, 7, 6, 6, 6, 1, 1, 8, 8, 0, 0};
/* Colour number of the softened edge next to colour b; -1 when it has none. */
static int cg_aa(int b) { return b == 9 ? 6 : b == 7 ? 6 : b == 6 ? 5 : b == 1 ? 5 : b == 8 ? 5 : -1; }
/* GRIDS: the letters drawn on the bands ('&' is the AE ligature) */
typedef struct {
    char ch;
    const char *r[10];
} CgGrid;
static const CgGrid CG_GRIDS[] = {
    {'C', {".+######", "+#######", "##+.....", "##......", "##......", "##......", "##......", "###.....", "########", ".#######"}},
    {'G', {".+######", "+#######", "##+.....", "##......", "##..####", "##..####", "##....##", "###..###", "########", ".######."}},
    {'R', {"######..", "#######.", "##...###", "##....##", "##...###", "#######.", "######..", "##..###.", "##...###", "##....##"}},
    {'U', {"##....##", "##....##", "##....##", "##....##", "##....##", "##....##", "##....##", "###..###", "########", ".######."}},
    {'H', {"##....##", "##....##", "##....##", "##....##", "########", "########", "##....##", "##....##", "##....##", "##....##"}},
    {'I', {"##", "##", "##", "##", "##", "##", "##", "##", "##", "##"}},
    {'T', {"######", "######", "..##..", "..##..", "..##..", "..##..", "..##..", "..##..", "..##..", "..##.."}},
    {'N', {"##...##", "###..##", "####.##", "##+#+##", "##.####", "##..###", "##...##", "##...##", "##...##", "##...##"}},
    {'M', {"##....##", "###..###", "########", "##+##+##", "##.##.##", "##....##", "##....##", "##....##", "##....##", "##....##"}},
    {'P', {"######..", "#######.", "##...###", "##....##", "##...###", "#######.", "######..", "##......", "##......", "##......"}},
    {'B', {"######..", "#######.", "##...###", "##...###", "#######.", "#######.", "##...###", "##....##", "########", "#######."}},
    {'W', {"##....##", "##....##", "##....##", "##....##", "##.##.##", "##.##.##", "##.##.##", "########", "###++###", ".##..##."}},
    {'&', {"....+######", "...+#######", "...##.##...", "..##..##...", "..##..#####", ".##...#####", ".#######...",
           "##....##...", "##....#####", "##....#####"}},
    {0, {0}}};
/* CUT: letters cut from the originals: v of the sprite, first and last column */
static const struct {
    char ch;
    int v0, a, b;
} CG_CUT[] = {{'S', 120, 1, 8}, {'V', 120, 21, 29}, {'E', 120, 31, 38}, {'L', 136, 1, 8}, {'O', 136, 11, 19},
              {'A', 136, 21, 29}, {'D', 136, 31, 38}, {0, 0, 0, 0}};
/* WORDS[lang]: (load word, width, letter width), (save word, ...); '&' = AE, '@' = A with two dots (A-umlaut) */
static const struct {
    const char *text;
    int W, lw;
} CG_WORDS[9][2] = {
    {{0, 0, 0}, {0, 0, 0}},
    {{"CHARGER", 0, 8}, {"ENREGISTRER", 0, 7}},
    {{"LADEN", 0, 8}, {"SPEICHERN", 0, 8}},
    {{"CARICA", 0, 8}, {"SALVA", 0, 8}},
    {{"LADEN", 0, 8}, {"OPSLAAN", 0, 8}},
    {{"CARGAR", 64, 8}, {"GUARDAR", 72, 7}},
    {{"CARREGAR", 0, 8}, {"GRAVAR", 0, 8}},
    {{"H@MTA", 0, 8}, {"SPARA", 0, 8}},
    {{"INDL&S", 0, 8}, {"GEM", 0, 8}},
};
#define CG_MAXW 160
typedef struct {
    int w;
    char r[10][16];
} CgLetter;
/* Makes a letter narrower by removing columns that repeat, until it fits w. */
static void cg_narrow(CgLetter *L, int w) {
    while (L->w > w) {
        int i, c, r, found = -1;
        for (i = 2; i < L->w - 2 && found < 0; i++) {
            int same = 1;
            for (r = 0; r < 10; r++) if (L->r[r][i] != L->r[r][i + 1]) {
                same = 0;
                break;
            }
            if (same) found = i;
        }
        if (found < 0) found = L->w / 2;
        for (r = 0; r < 10; r++) for (c = found; c < L->w - 1; c++) L->r[r][c] = L->r[r][c + 1];
        L->w--;
    }
}
/* Tells whether a pixel of the letter is ink. */
static int cg_ink(char m[16][CG_MAXW], int w, int a, int b) {
    return b >= 0 && b < 16 && a >= 0 && a < w && (m[b][a] == '#' || m[b][a] == '+');
}
/* letter(ch) of build(): a grid, or cut from the masks (load: v 136, save: v 120) with '?' made ink */
static int cg_letter(CgLetter *L, char ch, char masks[2][16][40]) {
    int i, r, x;
    for (i = 0; CG_GRIDS[i].ch; i++) if (CG_GRIDS[i].ch == ch) {
        L->w = (int)strlen(CG_GRIDS[i].r[0]);
        for (r = 0; r < 10; r++) memcpy(L->r[r], CG_GRIDS[i].r[r], (size_t)L->w);
        return 1;
    }
    for (i = 0; CG_CUT[i].ch; i++) if (CG_CUT[i].ch == ch) {
        char(*m)[40] = masks[CG_CUT[i].v0 == 136];
        L->w = CG_CUT[i].b - CG_CUT[i].a + 1;
        for (r = 0; r < 10; r++) for (x = 0; x < L->w; x++) {
            char c = m[4 + r][CG_CUT[i].a + x];
            L->r[r][x] = c == '?' ? '#' : c;
        }
        return 1;
    }
    g_err = 1;                                    /* (KeyError) */
    return 0;
}
/* word -> render -> words (*pW / 4 * 16); W 0 = the word's own width rounded up to 4 px */
static int cg_word(const char *text, int W, int lw, char masks[2][16][40], u16 *words, int *pW) {
    char m[16][CG_MAXW];
    int r, x, end = -1;
    char rows[12][CG_MAXW];
    int len = 0;
    memset(m, '.', sizeof m);
    for (; *text; text++) {
        CgLetter L;
        const char *dots = 0;
        char base = *text;
        if (base == '@') {
            base = 'A';
            dots = "..##.##.";
        }
        if (!cg_letter(&L, base, masks)) return 0;
        if (base != '&') cg_narrow(&L, lw);
        if (len + L.w + 1 >= CG_MAXW - 4) {
            g_err = 1;
            return 0;
        }
        for (x = 0; x < L.w; x++) {
            rows[0][len + x] = dots && x < (int)strlen(dots) ? dots[x] : '.';
            rows[1][len + x] = '.';
        }
        for (r = 0; r < 10; r++) memcpy(rows[2 + r] + len, L.r[r], (size_t)L.w);
        for (r = 0; r < 12; r++) rows[r][len + L.w] = '.';
        len += L.w + 1;
    }
    if (!W) W = (1 + len + 3) / 4 * 4;
    if (W > CG_MAXW) {
        g_err = 1;
        return 0;
    }
    for (r = 0; r < 12; r++) for (x = 0; x < W; x++)
        m[2 + r][x] = x == 0 ? '.' : x - 1 < len ? rows[r][x - 1] : '.';
    for (r = 0; r < 16; r++) for (x = 0; x < W; x++) if ((m[r][x] == '#' || m[r][x] == '+') && x > end) end = x;
    end += 1;
    for (r = 0; r < 16; r++)
        for (x = 0; x < W; x += 4) {
            int k, wv = 0;
            for (k = 0; k < 4; k++) {
                char ch = m[r][x + k];
                int v;
                /* (KeyError) */
                if ((ch == '#' || ch == '+') && !CG_BAND[r]) {
                    g_err = 1;
                    v = 0;
                } else if (ch == '#') v = CG_BAND[r];
                else if (ch == '+') v = cg_aa(CG_BAND[r]);
                else if (cg_ink(m, W, x + k - 1, r)
                         || (cg_ink(m, W, x + k, r - 1) && (cg_ink(m, W, x + k - 1, r - 1) || r == 14)))
                    v = 5;
                else v = (r >= 10 && x + k <= end) ? 12 : 0;
                wv |= v << (4 * k);
            }
            *words++ = (u16)wv;
        }
    *pW = W;
    return !g_err;
}

/* ================================================================== the TBTK image */
typedef struct {
    u8 *b;
    size_t n, cap;
    int count;
} Out;
/* Appends bytes to the output. */
static void out_put(Out *o, const void *d, size_t n) {
    if (o->n + n > o->cap) {
        size_t c = o->cap ? o->cap * 2 : 65536;
        u8 *nb;
        while (c < o->n + n) c *= 2;
        nb = (u8 *)realloc(o->b, c);
        if (!nb) {
            g_err = 1;
            return;
        }
        o->b = nb;
        o->cap = c;
    }
    memcpy(o->b + o->n, d, n);
    o->n += n;
}
/* Appends a 16-bit number to the output. */
static void out_u16(Out *o, unsigned v) {
    u8 b[2];
    b[0] = (u8)v;
    b[1] = (u8)(v >> 8);
    out_put(o, b, 2);
}
typedef struct {
    int kx, ky, kw, kh;
    u32 hash;
} Key;
/* page_key(): the key rect of a 4bpp page stored `stride` bytes a row, uploaded at VRAM word (vx, vy) */
static int page_key(Key *k, const u8 *page, size_t n, int stride, int vx, int vy, int u, int v, int w, int h) {
    int r, i;
    u32 hh = 2166136261u;
    if ((size_t)(v + h - 1) * stride + u / 2 + 2 * (w / 4) > n) return 0;
    for (r = v; r < v + h; r++) for (i = 0; i < w / 4; i++) {
        hh = (hh ^ page[r * stride + u / 2 + 2 * i]) * 16777619u;
        hh = (hh ^ page[r * stride + u / 2 + 2 * i + 1]) * 16777619u;
    }
    k->kx = vx + u / 4;
    k->ky = vy + v;
    k->kw = w / 4;
    k->kh = h;
    k->hash = hh;
    return 1;
}
/* Appends a VRAM rectangle, with the check of the picture it belongs to. */
static void out_rect(Out *o, int x, int y, int w, int h, const u16 *words, const Key *k) {
    int i;
    u8 hb[4];
    out_u16(o, (unsigned)x);
    out_u16(o, (unsigned)y);
    out_u16(o, (unsigned)w);
    out_u16(o, (unsigned)h);
    out_u16(o, (unsigned)k->kx);
    out_u16(o, (unsigned)k->ky);
    out_u16(o, (unsigned)k->kw);
    out_u16(o, (unsigned)k->kh);
    hb[0] = (u8)k->hash;
    hb[1] = (u8)(k->hash >> 8);
    hb[2] = (u8)(k->hash >> 16);
    hb[3] = (u8)(k->hash >> 24);
    out_put(o, hb, 4);
    for (i = 0; i < w * h; i++) out_u16(o, words[i]);
    o->count++;
}

/* Redraws the save menu's words for loading and saving in another language, from the disc's own letters. */
static int part_cargar_guardar(Out *o, const u8 *page, size_t n, int lang) {
    Key k;
    u16 w1[CG_MAXW / 4 * 16], w2[CG_MAXW / 4 * 16];
    char masks[2][16][40];
    int r, x, i, W1, W2;
    if (lang < 1 || lang > 8) return 0;
    if (!page_key(&k, page, n, 384, 64, 0, 168, 120, 40, 32)) return 0;
    if ((size_t)(136 + 15) * 384 + (168 + 39) / 2 >= n) return 0;
    for (i = 0; i < 2; i++)                       /* masks[0]: v 120 (SAVE), masks[1]: v 136 (LOAD) */
        for (r = 0; r < 16; r++)
            for (x = 0; x < 40; x++) {
                int u = 168 + x,
                    v = (i ? 136 : 120) + r,
                    c = (page[v * 384 + (u >> 1)] >> (4 * (u & 1))) & 15,
                    b = CG_BAND[r];
                int inset = c == 1 || c == 6 || c == 7 || c == 8 || c == 9;
                masks[i][r][x] = (inset && b && c == b) ? '#' : (b && c == cg_aa(b) && c != 5) ? '+' : inset ? '?' : '.';
            }
    if (!cg_word(CG_WORDS[lang][0].text, CG_WORDS[lang][0].W, CG_WORDS[lang][0].lw, masks, w1, &W1)) return 0;
    if (!cg_word(CG_WORDS[lang][1].text, CG_WORDS[lang][1].W, CG_WORDS[lang][1].lw, masks, w2, &W2)) return 0;
    out_rect(o, 64, 160, W1 / 4, 16, w1, &k);
    out_rect(o, 64, 176, W2 / 4, 16, w2, &k);
    return 2;
}

/* ================================================================== CARGANDO (cargando.py) */
#define CA_PW 112
#define CA_PH 64
#define CA_K 8
static const u8 *ca_raw;
/* Reads a pixel of the "loading" picture. */
static int ca_px(int x, int y) { return (ca_raw[y * 128 + (x >> 1)] >> (4 * (x & 1))) & 15; }
/* Tells whether a colour number is background in that picture. */
static int ca_bg(int v) { return v == 0 || v == 2 || v == 3 || v == 10 || v == 11; }
/* Collects the connected pixels that start at a point. */
static Map *ca_comp(int sx, int sy) {
    Map *c = map_new();
    int *st = (int *)malloc(sizeof(int) * 2 * (CA_PW * CA_PH + 8)),
        sp = 0,
        d;
    static const int dx4[4] = {1, -1, 0, 0},
                     dy4[4] = {0, 0, 1, -1};
    if (!c || !st) {
        free(st);
        map_free(&c);
        g_err = 1;
        return 0;
    }
    mset(c, sx, sy, 1);
    st[sp++] = sx;
    st[sp++] = sy;
    while (sp) {
        int b = st[--sp],
            a = st[--sp];
        for (d = 0; d < 4; d++) {
            int px = a + dx4[d],
                py = b + dy4[d];
            if (px >= 0 && px < CA_PW && py >= 0 && py < CA_PH && !mhas(c, px, py) && !ca_bg(ca_px(px, py))) {
                mset(c, px, py, 1);
                st[sp++] = px;
                st[sp++] = py;
            }
        }
    }
    free(st);
    return c;
}
/* Distance to the nearest pixel of a given set of colours. */
static int ca_near(int x, int y, unsigned cols) {
    int best = 99, xx, yy;
    for (yy = y - 3; yy <= y + 3; yy++) for (xx = x - 3; xx <= x + 3; xx++)
        if (xx >= 0 && xx < CA_PW && yy >= 0 && yy < CA_PH && (cols >> ca_px(xx, yy) & 1)) {
            int d = abs(xx - x) + abs(yy - y);
            if (d < best) best = d;
        }
    return best;
}
/* grab(seed, keep): keep 0 none, 1 = A rule, 2 = D rule */
static Map *ca_grab(int sx, int sy, int keep) {
    Map *c = ca_comp(sx, sy),
        *out = 0,
        *res = 0;
    int x, y, x0, y0, x1, y1;
    const unsigned S615 = 1u << 6 | 1u << 15,
                   S714 = 1u << 7 | 1u << 14;
    if (!c) return 0;
    if (keep) MFOR(c, x, y) {
        int a = ca_near(x, y, S615),
            b = ca_near(x, y, S714);
        if (keep == 1 ? !(a <= b) : !(b < a)) mset(c, x, y, -1);
    }
    mbbox(c, &x0, &y0, &x1, &y1);
    x0--;
    x1++;
    y0--;
    y1++;
    out = map_new();
    {
        int *st = (int *)malloc(sizeof(int) * 2 * ((x1 - x0 + 1) * (y1 - y0 + 1) + 8)),
            sp = 0,
            d;
        static const int dx4[4] = {1, -1, 0, 0},
                         dy4[4] = {0, 0, 1, -1};
        if (!st || !out) {
            free(st);
            map_free(&c);
            map_free(&out);
            g_err = 1;
            return 0;
        }
        mset(out, x0, y0, 1);
        st[sp++] = x0;
        st[sp++] = y0;
        while (sp) {
            int b = st[--sp],
                a = st[--sp];
            for (d = 0; d < 4; d++) {
                int px = a + dx4[d],
                    py = b + dy4[d];
                if (px >= x0 && px <= x1 && py >= y0 && py <= y1 && !mhas(out, px, py) && !mhas(c, px, py)) {
                    mset(out, px, py, 1);
                    st[sp++] = px;
                    st[sp++] = py;
                }
            }
        }
        free(st);
    }
    {   /* allp = c | holes; x0, y0 = its minimum (the holes lie inside c's box) */
        int ax0 = 1 << 20,
            ay0 = 1 << 20;
        for (y = y0; y <= y1; y++) for (x = x0; x <= x1; x++)
            if (mhas(c, x, y) || !mhas(out, x, y)) {
                if (x < ax0) ax0 = x;
                if (y < ay0) ay0 = y;
            }
        res = map_new();
        if (res) for (y = y0; y <= y1; y++) for (x = x0; x <= x1; x++) {
            if (mhas(c, x, y)) mset(res, x - ax0, y - ay0, ca_px(x, y));
            else if (!mhas(out, x, y)) mset(res, x - ax0, y - ay0, 2);
        }
    }
    map_free(&c);
    map_free(&out);
    return res;
}
/* Recolours a letter with a fill and a shadow colour. */
static Map *ca_shade(const Map *m, int fill, int shd) {
    int cnt[16] = {0}, first[16], order = 0, x, y, top = -1, c;
    Map *o;
    for (c = 0; c < 16; c++) first[c] = 1 << 30;
    MFOR(m, x, y) {
        int v = mget(m, x, y);
        if (!cnt[v]) first[v] = order++;
        cnt[v]++;
    }
    for (c = 0; c < 16; c++)
        if (cnt[c] && c != 2 && c != 9
            && (top < 0 || cnt[c] > cnt[top] || (cnt[c] == cnt[top] && first[c] < first[top])))
            top = c;
    /* (old[0] of an empty list) */
    if (top < 0) {
        g_err = 1;
        return 0;
    }
    o = map_new();
    if (o) MFOR(m, x, y) {
        int v = mget(m, x, y);
        mset(o, x, y, v == top ? fill : (v == 2 || v == 9) ? v : cnt[v] ? shd : v);
    }
    return o;
}
/* Enlarges a letter and smooths its edges. */
static Map *ca_upscale(const Map *m, double sc) {
    int x0, y0, W0, H0, W1, H1, x, y, i, j;
    Img im, bl, sm;
    Map *out;
    mbbox(m, &x0, &y0, &W0, &H0);
    W0 += 1;
    H0 += 1;
    im = img_new(W0 * 8, H0 * 8);
    if (g_err) return 0;
    MFOR(m, x, y) for (i = 0; i < 8; i++) for (j = 0; j < 8; j++) PIX(&im, x * 8 + i, y * 8 + j) = 255;
    W1 = py_round(W0 * sc);
    H1 = py_round(H0 * sc);
    bl = gaussian_blur(&im, 5.0f);
    sm = resize_box(&bl, W1, H1);
    img_free(&im);
    img_free(&bl);
    out = map_new();
    if (!g_err && out)
        for (y = 0; y < H1; y++) for (x = 0; x < W1; x++)
            if (PIX(&sm, x, y) >= 128) {
                int sx = (int)((x + 0.5) / sc),
                    sy = (int)((y + 0.5) / sc),
                    v,
                    qx,
                    qy;
                if (sx > W0 - 1) sx = W0 - 1;
                if (sy > H0 - 1) sy = H0 - 1;
                v = mget(m, sx, sy);
                if (v < 0) {
                    long best = -1;
                    MFOR(m, qx, qy) {
                        long d = (long)(qx - sx) * (qx - sx) + (long)(qy - sy) * (qy - sy);
                        if (best < 0 || d < best) {
                            best = d;
                            v = mget(m, qx, qy);
                        }
                    }
                }
                mset(out, x, y, v);
            }
    img_free(&sm);
    return out;
}
/* Rotates a shape by some degrees. */
static Map *ca_rot_mask(const Map *pts, double deg) {
    const int k = 8;
    int x0, y0, W0, H0, x, y, W1, H1;
    Img im, rot, sm;
    Map *out, *res;
    mbbox(pts, &x0, &y0, &W0, &H0);
    W0 += 1;
    H0 += 1;
    im = img_new(W0 * k, H0 * k);
    if (g_err) return 0;
    MFOR(pts, x, y) draw_rectangle(&im, x * k, y * k, x * k + k - 1, y * k + k - 1);
    rot = rotate_expand(&im, deg);
    img_free(&im);
    if (g_err) return 0;
    W1 = rot.w / k;
    H1 = rot.h / k;
    sm = resize_box(&rot, W1, H1);
    img_free(&rot);
    out = map_new();
    if (!g_err && out) for (y = 0; y < H1; y++) for (x = 0; x < W1; x++) if (PIX(&sm, x, y) >= 128) mset(out, x, y, 1);
    img_free(&sm);
    if (g_err) {
        map_free(&out);
        return 0;
    }
    mbbox(out, &x0, &y0, &W1, &H1);
    res = map_shift(out, -x0, -y0);
    map_free(&out);
    return res;
}
static Map *despike(Map *body) {      /* takes body */
    int pass, x, y;
    for (pass = 0; pass < 2 && body; pass++) {
        Map *o = map_new();
        if (o) MFOR(body, x, y) if (n4(body, x, y) >= 2) mset(o, x, y, 1);
        map_free(&body);
        body = o;
    }
    return body;
}
/* Colours a shape: body, holes and shadow. */
static Map *ca_colour(const Map *body, const Map *holes, int fill, int shd) {
    Map *m = map_new();
    int x, y;
    if (!m) return 0;
    MFOR(body, x, y) {
        int out4 = 0, hole4 = 0, d;
        static const int dx4[4] = {1, -1, 0, 0},
                         dy4[4] = {0, 0, 1, -1};
        for (d = 0; d < 4; d++) {
            int qx = x + dx4[d],
                qy = y + dy4[d];
            if (!mhas(body, qx, qy) && !mhas(holes, qx, qy)) out4 = 1;
            if (mhas(holes, qx, qy)) hole4 = 1;
        }
        if (out4) mset(m, x, y, 9);
        else if (hole4) mset(m, x, y, shd);
        else if (mhas(body, x + 1, y) && !mhas(body, x + 2, y) && !mhas(holes, x + 2, y)) mset(m, x, y, shd);
        else mset(m, x, y, fill);
    }
    if (holes) MFOR(holes, x, y) mset(m, x, y, 2);
    return m;
}
/* Adds the orange streak of the original lettering. */
static void ca_orange_streak(Map *m) {
    Map *snap = map_new();
    int x, y;
    if (!snap) return;
    memcpy(snap->v, m->v, sizeof m->v);
    MFOR(snap, x, y) if (mget(snap, x, y) == 8 && mget(snap, x - 1, y) == 9) mset(m, x, y, 12);
    map_free(&snap);
}
/* Builds the big letter C from the picture's G. */
static Map *ca_big_c(const Map *G) {
    Map *c = map_new(),
        *up,
        *mask,
        *body,
        *res;
    int x, y;
    if (!c) return 0;
    MFOR(G, x, y) if (y <= 8) {
        int v = mget(G, x, y);
        v = v == 6 ? 8 : v == 15 ? 12 : v;
        mset(c, x, y, v);
        mset(c, x, 17 - y, v);
    }
    up = ca_upscale(c, 1.95);
    map_free(&c);
    if (!up) return 0;
    mask = ca_rot_mask(up, 12);
    map_free(&up);
    if (!mask) return 0;
    body = despike(mask);
    if (!body) return 0;
    res = ca_colour(body, 0, 8, 12);
    map_free(&body);
    if (res) ca_orange_streak(res);
    return res;
}
typedef void (*ca_draw_fn)(Img *);
/* Draws a shape at a large size and reduces it, so that its edges are smooth. */
static Map *ca_ss_mask(ca_draw_fn fn, int w, int h, double shear) {
    Img im = img_new(w * CA_K, h * CA_K),
        sm;
    Map *m;
    int x, y;
    if (g_err) return 0;
    fn(&im);
    if (shear != 0) {
        double a[6];
        Img t;
        a[0] = 1;
        a[1] = shear;
        a[2] = -shear * h * CA_K;
        a[3] = 0;
        a[4] = 1;
        a[5] = 0;
        t = transform_affine(&im, im.w, im.h, a);
        img_free(&im);
        im = t;
    }
    sm = resize_box(&im, w, h);
    img_free(&im);
    m = map_new();
    if (!g_err && m) for (y = 0; y < h; y++) for (x = 0; x < w; x++) if (PIX(&sm, x, y) >= 128) mset(m, x, y, 1);
    img_free(&sm);
    return m;
}
/* Adds the points of a Bezier curve to a polygon. */
static void ca_bez(double *out, double p0x, double p0y, double p1x, double p1y, double p2x, double p2y) {
    int i;
    for (i = 0; i <= 12; i++) {
        double t = i / 12.0,
               u = 1 - t;
        out[2 * i] = (u * u * p0x + 2 * u * t * p1x + t * t * p2x) * CA_K;
        out[2 * i + 1] = (u * u * p0y + 2 * u * t * p1y + t * t * p2y) * CA_K;
    }
}
/* Draws the outline of the big letter R. */
static void ca_r_draw(Img *im) {
    double poly[52];
    draw_rectangle(im, 1 * CA_K, 0.5 * CA_K, 6.5 * CA_K, 20 * CA_K);
    draw_rounded_rectangle(im, 1 * CA_K, 0.3 * CA_K, 15.5 * CA_K, 12.2 * CA_K, 5.8 * CA_K);
    ca_bez(poly, 6.5, 10, 11.5, 12, 16.5, 20);
    ca_bez(poly + 26, 11.3, 20, 8.8, 14.6, 6.5, 14);
    draw_polygon(im, 26, poly);
}
/* Draws the hole of the big letter R. */
static void ca_r_hole(Img *im) { draw_rounded_rectangle(im, 6.3 * CA_K, 4 * CA_K, 11 * CA_K, 8.5 * CA_K, 1.9 * CA_K); }
/* Builds the big letter R. */
static Map *ca_big_r(void) {
    Map *body = ca_ss_mask(ca_r_draw, 18, 21, -0.12),
        *hh = ca_ss_mask(ca_r_hole, 18, 21, -0.12),
        *r,
        *res;
    int x, y, x0, y0, x1, y1;
    if (!body || !hh) {
        map_free(&body);
        map_free(&hh);
        return 0;
    }
    MFOR(hh, x, y) mset(body, x, y, -1);
    body = despike(body);
    if (!body) {
        map_free(&hh);
        return 0;
    }
    MFOR(body, x, y) mset(hh, x, y, -1);
    r = ca_colour(body, hh, 7, 14);
    map_free(&body);
    map_free(&hh);
    if (!r) return 0;
    mbbox(r, &x0, &y0, &x1, &y1);
    res = map_shift(r, -x0, 0);
    map_free(&r);
    return res;
}
/* version 1 of cargando.py (image_v1, 144 x 71): kept, not used while CARGANDO_VERSION is 2 */
__attribute__((unused)) static int part_cargando_v1(Out *o, const u8 *raw, size_t n) {
    Key k;
    Map *O, *A, *D, *N, *G, *row[8] = {0}, *tmp;
    u16 words[36 * 71];
    static const int base[8] = {-14, 1, 1, 3, 4, 3, 6, 6},
                     arc[8] = {16, 7, 2, 0, 0, 2, 7, 16};
    int i, x, y, wd[8], sum = 0, ok = 0;
    signed char can[71][144];
    if (n < 72 * 128) return 0;
    if (!page_key(&k, raw, n, 128, 0, 0, 0, 0, 256, 72)) return 0;
    ca_raw = raw;
    O = ca_grab(32, 45, 0);
    A = ca_grab(48, 45, 1);
    D = ca_grab(60, 45, 2);
    N = ca_grab(80, 45, 0);
    G = ca_grab(93, 47, 0);
    if (g_err || !O || !A || !D || !N || !G) goto done;
    row[0] = ca_big_c(G);
    tmp = ca_shade(A, 5, 4);
    row[1] = tmp ? ca_upscale(tmp, 1.18) : 0;
    map_free(&tmp);
    row[2] = ca_big_r();
    row[3] = G;
    row[4] = ca_shade(A, 1, 9);
    row[5] = N;
    row[6] = D;
    row[7] = O;
    for (i = 0; i < 8; i++) {
        int x0, y0, y1;
        if (!row[i]) goto done;
        mbbox(row[i], &x0, &y0, &wd[i], &y1);
        wd[i] += 1;
        sum += wd[i];
    }
    if (g_err) goto done;
    memset(can, 0, sizeof can);
    {
        int ox[8],
            oy[8],
            xx = py_floordiv(144 - (sum + -3 * 7), 2),
            it;
        for (i = 0; i < 8; i++) {
            ox[i] = xx;
            oy[i] = 12 + base[i] + arc[i];
            xx += wd[i] + -3;
        }
        for (it = 7; it >= 0; it--) {          /* back to front */
            const Map *m = row[it];
            int kk, dx, dy;
            MFOR(m, x, y) for (kk = 0; kk <= 3; kk++) for (dx = -1; dx <= 1; dx++) for (dy = -1; dy <= 1; dy++) {
                int cx = ox[it] + x + dx - py_floordiv(kk + 1, 3),
                    cy = oy[it] + y + dy + kk;
                if (cx >= 0 && cx < 144 && cy >= 0 && cy < 71) can[cy][cx] = 2;
            }
            MFOR(m, x, y) {
                int cx = ox[it] + x,
                    cy = oy[it] + y;
                if (cx >= 0 && cx < 144 && cy >= 0 && cy < 71) can[cy][cx] = (signed char)mget(m, x, y);
            }
        }
    }
    for (y = 0; y < 71; y++) for (x = 0; x < 144; x += 4)
        words[y * 36 + x / 4] = (u16)(can[y][x] | can[y][x + 1] << 4 | can[y][x + 2] << 8 | can[y][x + 3] << 12);
    if (g_err) goto done;
    out_rect(o, 0, 72, 36, 71, words, &k);
    ok = 1;
done:
    map_free(&row[0]);
    map_free(&row[1]);
    map_free(&row[2]);
    map_free(&row[4]);
    map_free(&O);
    map_free(&A);
    map_free(&D);
    map_free(&N);
    map_free(&G);
    return ok;
}

/* version 2 of cargando.py (image_v2, 108 x 34): letters at the logo's own size, a hand-drawn C and R */
#define CARGANDO_VERSION 2
static const char *const CA_C_GRID[] = {
    "......999999........", "....99c8888c999.....", "...9c88888888889....", "..9c8888888888889...",
    "..9888888888888889..", ".9c888888888888889..", ".9888888c99988889...", "9c8888889...9889....",
    "98888889.....99.....", "9888889.............", "9888889.............", "9888889.............",
    "9888889.............", "9888889.............", "98888889............", ".9888889......99....",
    ".98888889....9c89...", "..988888c9999c8889..", "..988888888888888c99", "...98888888888888889",
    "....988888888888889.", ".....9888888888889..", "......99888888c99...", "........9999999.....", 0};
static const char *const CA_R_GRID[] = {
    "9999999.........", "977777e99.......", "97777777e9......", "977777777e9.....", "9777222777e9....",
    "9777222777e9....", "9777222777e9....", "97777777e99.....", "977777777e99....", "977777977777e9..",
    "97779.97777777e9", "97779..9777777e9", "97779...9777779.", "97779....97779..", "97779.....999...",
    "99999...........", 0};
/* Builds a map from rows of characters. */
static Map *ca_grid(const char *const *rows) {
    Map *m = map_new();
    int x, y;
    if (m) for (y = 0; rows[y]; y++) for (x = 0; rows[y][x]; x++) {
        char c = rows[y][x];
        if (c != '.') mset(m, x, y, c <= '9' ? c - '0' : c - 'a' + 10);
    }
    return m;
}
#define CA2_W 180
#define CA2_H 60
/* Redraws the loading screen's "NOW LOADING" as "CARGANDO" from the disc's own letters. */
static int part_cargando(Out *o, const u8 *raw, size_t n) {
    Key k;
    Map *O, *A, *D, *N, *G, *row[8] = {0};
    u16 words[27 * 34];
    static const int arc[8] = {11, 6, 2, 0, 0, 2, 6, 11};
    int i, x, y, wd[8], ht[8], hmax = 0, sum = 0, ok = 0, x0 = CA2_W, y0 = CA2_H, x1 = -1, y1 = -1;
    static signed char can[CA2_H][CA2_W], sof[CA2_H][CA2_W];
    if (n < 72 * 128) return 0;
    if (!page_key(&k, raw, n, 128, 0, 0, 0, 0, 256, 72)) return 0;
    ca_raw = raw;
    O = ca_grab(32, 45, 0);
    A = ca_grab(48, 45, 1);
    D = ca_grab(60, 45, 2);
    N = ca_grab(80, 45, 0);
    G = ca_grab(93, 47, 0);
    if (g_err || !O || !A || !D || !N || !G) goto done;
    row[0] = ca_grid(CA_C_GRID);
    row[1] = map_new();
    if (row[1]) MFOR(A, x, y) {
        int v = mget(A, x, y);
        mset(row[1], x, y, v == 6 || v == 15 ? 5 : v);
    }
    row[2] = ca_grid(CA_R_GRID);
    row[3] = G;
    row[4] = ca_shade(A, 1, 9);
    row[5] = N;
    row[6] = D;
    row[7] = O;
    for (i = 0; i < 8; i++) {
        int bx0, by0, bx1, by1;
        if (!row[i]) goto done;
        mbbox(row[i], &bx0, &by0, &bx1, &by1);
        wd[i] = bx1 + 1;
        ht[i] = by1 + 1;
        sum += wd[i];
        if (i && ht[i] > hmax) hmax = ht[i];
    }
    if (g_err) goto done;
    memset(can, 0, sizeof can);
    {
        int ox[8],
            oy[8],
            xx = py_floordiv(CA2_W - (sum + -3 * 7), 2),
            it;
        for (i = 0; i < 8; i++) {
            ox[i] = xx;
            oy[i] = 4 + arc[i] + (i == 0 ? -7 : hmax - ht[i]);
            xx += wd[i] + -3;
        }
        for (it = 7; it >= 0; it--) {          /* back to front */
            const Map *m = row[it];
            int kk, dx, dy;
            MFOR(m, x, y) for (kk = 0; kk <= 3; kk++) for (dx = -1; dx <= 1; dx++) for (dy = -1; dy <= 1; dy++) {
                int cx = ox[it] + x + dx - py_floordiv(kk + 1, 3),
                    cy = oy[it] + y + dy + kk;
                if (cx >= 0 && cx < CA2_W && cy >= 0 && cy < CA2_H) can[cy][cx] = 2;
            }
            MFOR(m, x, y) {
                int cx = ox[it] + x,
                    cy = oy[it] + y;
                if (cx >= 0 && cx < CA2_W && cy >= 0 && cy < CA2_H) can[cy][cx] = (signed char)mget(m, x, y);
            }
        }
    }
    /* _soften: the outer edge of the dark shape in the browns 3 / 10 */
    memcpy(sof, can, sizeof sof);
    for (y = 0; y < CA2_H; y++) for (x = 0; x < CA2_W; x++) {
        int nb = 0;
        if (can[y][x] != 2) continue;
        nb += x + 1 < CA2_W && can[y][x + 1];
        nb += x > 0 && can[y][x - 1];
        nb += y + 1 < CA2_H && can[y + 1][x];
        nb += y > 0 && can[y - 1][x];
        if (nb <= 2) sof[y][x] = 3;
        else if (nb == 3 && !(y + 1 < CA2_H && can[y + 1][x])) sof[y][x] = 10;
    }
    for (y = 0; y < CA2_H; y++) for (x = 0; x < CA2_W; x++) if (sof[y][x]) {
        if (x < x0) x0 = x;
        if (x > x1) x1 = x;
        if (y < y0) y0 = y;
        if (y > y1) y1 = y;
    }
    if (x1 < 0 || x1 - x0 + 1 > 108 || y1 - y0 + 1 > 34) goto done;
    for (y = 0; y < 34; y++) for (x = 0; x < 108; x += 4) {
        int q[4], j;
        for (j = 0; j < 4; j++) {
            int sx = x0 + x + j,
                sy = y0 + y;
            q[j] = sx < CA2_W && sy < CA2_H ? sof[sy][sx] : 0;
        }
        words[y * 27 + x / 4] = (u16)(q[0] | q[1] << 4 | q[2] << 8 | q[3] << 12);
    }
    out_rect(o, 0, 72, 27, 34, words, &k);
    ok = 1;
done:
    map_free(&row[0]);
    map_free(&row[1]);
    map_free(&row[2]);
    map_free(&row[4]);
    map_free(&O);
    map_free(&A);
    map_free(&D);
    map_free(&N);
    map_free(&G);
    return ok;
}

/* ---- the other languages (cargando.py _word and image_v2 with lang != 5) */
enum { CF_RED, CF_YELLOW, CF_ORANGE, CF_GREEN, CF_BLUE, CF_PINK };     /* FAMS order */
static const int CA_FAM[6][2] = {{8, 12}, {5, 5}, {4, 11}, {6, 15}, {7, 14}, {1, 1}};
/* Colour family that a colour number belongs to. */
static int ca_fam_of(int v) {
    return v == 8 ? CF_RED : v == 5 ? CF_YELLOW : v == 4 ? CF_ORANGE : v == 6 ? CF_GREEN : v == 7 ? CF_BLUE
         : v == 1 ? CF_PINK : -1;
}
/* _family(m): the family most of the letter's pixels belong to (-1: none) */
static int ca_family(const Map *m) {
    int cnt[6] = {0}, first[6], order = 0, x, y, f, best = -1;
    for (f = 0; f < 6; f++) first[f] = 1 << 30;
    MFOR(m, x, y) {
        f = ca_fam_of(mget(m, x, y));
        if (f < 0) continue;
        if (!cnt[f]) first[f] = order++;
        cnt[f]++;
    }
    for (f = 0; f < 6; f++)
        if (cnt[f] && (best < 0 || cnt[f] > cnt[best] || (cnt[f] == cnt[best] && first[f] < first[best]))) best = f;
    return best;
}
static Map *ca_norm(Map *m) {     /* takes m */
    int x0, y0, x1, y1;
    Map *r;
    if (!m) return 0;
    mbbox(m, &x0, &y0, &x1, &y1);
    r = map_shift(m, -x0, -y0);
    map_free(&m);
    return r;
}
/* Copies a map. */
static Map *ca_copy(const Map *m) { return map_shift(m, 0, 0); }
/* _fill(rows, fam): F the fill, S the shade, a digit its own index */
static Map *ca_fill(const char *const *rows, int fam) {
    Map *m = map_new();
    int x, y;
    if (m) for (y = 0; rows[y]; y++) for (x = 0; rows[y][x]; x++) {
        char c = rows[y][x];
        if (c == '.') continue;
        mset(m, x, y, c == 'F' ? CA_FAM[fam][0] : c == 'S' ? CA_FAM[fam][1] : c <= '9' ? c - '0' : c - 'a' + 10);
    }
    return m;
}
/* a silhouette ('#') shaded as one colour (white rim, fill) */
static Map *ca_sil(const char *const *rows, int f) {
    Map *b = map_new(), *m;
    int x, y;
    if (!b) return 0;
    for (y = 0; rows[y]; y++) for (x = 0; rows[y][x]; x++) if (rows[y][x] == '#') mset(b, x, y, 1);
    m = ca_colour(b, 0, f, f);
    map_free(&b);
    return m;
}
/* the body of a mask image (>= thr), spurs dropped */
static Map *ca_body(const Img *sm, int thr) {
    Map *b = map_new();
    int x, y;
    if (!b) return 0;
    for (y = 0; y < sm->h; y++) for (x = 0; x < sm->w; x++) if (PIX(sm, x, y) >= thr) mset(b, x, y, 1);
    return despike(b);
}
/* _turn(m, deg, fam): two whole-pixel shears, then shaded again in one colour (takes m) */
static Map *ca_turn(Map *m, double deg, int fam) {
    double t, sn;
    int x, y, x0, y0, x1, y1, H, W2, rx0;
    Map *rows, *cols, *body, *holes, *r;
    if (!deg || !m) return m;
    if (fam < 0) fam = ca_family(m);
    if (fam < 0) fam = CF_YELLOW;
    t = g_tan(deg * (M_PI / 180.0));
    sn = g_sin(deg * (M_PI / 180.0));
    mbbox(m, &x0, &y0, &x1, &y1);
    H = y1 + 1;
    rows = map_new();
    if (!rows) {
        map_free(&m);
        return 0;
    }
    MFOR(m, x, y) mset(rows, x + py_round((H / 2.0 - y) * t), y, mget(m, x, y));
    map_free(&m);
    mbbox(rows, &rx0, &y0, &x1, &y1);
    W2 = x1 + 1;
    cols = map_new();
    if (cols) MFOR(rows, x, y) mset(cols, x, y + py_round((x - (rx0 + W2) / 2.0) * sn), mget(rows, x, y));
    map_free(&rows);
    if (!cols) return 0;
    body = map_new();
    holes = map_new();
    if (body && holes) MFOR(cols, x, y) mset(mget(cols, x, y) == 2 ? holes : body, x, y, 1);
    map_free(&cols);
    body = despike(body);
    if (!body || !holes) {
        map_free(&body);
        map_free(&holes);
        return 0;
    }
    MFOR(body, x, y) mset(holes, x, y, -1);
    r = ca_colour(body, holes, CA_FAM[fam][0], CA_FAM[fam][0]);
    map_free(&body);
    map_free(&holes);
    return ca_norm(r);
}
/* _poly_letter(polys, deg, fam): polygons in pixels, drawn 8x already turned, reduced; the empties the border does
   not reach are holes.  polys: npoly polygons of np[i] points */
static Map *ca_poly_letter(const double *polys, const int *np, int npoly, double deg, int fam) {
    const int k = 8;
    double a = deg * (M_PI / 180.0),
           ca = g_cos(a),
           sa = g_sin(a),
           mnx = 1e9, mxx = -1e9, mny = 1e9, mxy = -1e9, cx, cy, q[16];
    int W, H, i, j, x, y, sp = 0, tot = 0;
    const double *p = polys;
    Img im, sm;
    Map *body, *out, *holes, *r;
    int *st;
    for (i = 0; i < npoly; i++) tot += np[i];
    for (i = 0; i < tot; i++) {
        if (p[2 * i] < mnx) mnx = p[2 * i];
        if (p[2 * i] > mxx) mxx = p[2 * i];
        if (p[2 * i + 1] < mny) mny = p[2 * i + 1];
        if (p[2 * i + 1] > mxy) mxy = p[2 * i + 1];
    }
    cx = (mnx + mxx) / 2;
    cy = (mny + mxy) / 2;
    W = (int)(mxx - mnx) + 14;
    H = (int)(mxy - mny) + 14;
    im = img_new(W * k, H * k);
    if (g_err) return 0;
    for (i = 0; i < npoly; i++) {
        for (j = 0; j < np[i] && j < 8; j++) {
            double x0 = p[2 * j], y0 = p[2 * j + 1];
            q[2 * j] = ((x0 - cx) * ca - (y0 - cy) * sa + W / 2.0) * k;
            q[2 * j + 1] = ((x0 - cx) * sa + (y0 - cy) * ca + H / 2.0) * k;
        }
        draw_polygon(&im, np[i], q);
        p += 2 * np[i];
    }
    sm = resize_box(&im, W, H);
    img_free(&im);
    if (g_err) return 0;
    body = ca_body(&sm, 128);
    img_free(&sm);
    out = map_new();
    holes = map_new();
    st = (int *)malloc(sizeof(int) * 2 * (W * H * 4 + 8));
    if (!body || !out || !holes || !st) {
        map_free(&body);
        map_free(&out);
        map_free(&holes);
        free(st);
        g_err = 1;
        return 0;
    }
    st[sp++] = 0;
    st[sp++] = 0;
    while (sp) {               /* what the border reaches is outside */
        y = st[--sp];
        x = st[--sp];
        if (mhas(out, x, y) || mhas(body, x, y) || x < 0 || x >= W || y < 0 || y >= H) continue;
        mset(out, x, y, 1);
        st[sp++] = x + 1;
        st[sp++] = y;
        st[sp++] = x - 1;
        st[sp++] = y;
        st[sp++] = x;
        st[sp++] = y + 1;
        st[sp++] = x;
        st[sp++] = y - 1;
    }
    free(st);
    for (y = 0; y < H; y++) for (x = 0; x < W; x++) if (!mhas(body, x, y) && !mhas(out, x, y)) mset(holes, x, y, 1);
    r = ca_colour(body, holes, CA_FAM[fam][0], CA_FAM[fam][0]);
    map_free(&body);
    map_free(&out);
    map_free(&holes);
    return ca_norm(r);
}
/* N drawn (the disc's N leaning the other way), E and AE as cut paper (pixels) */
static const double CA_N_POLY[] = {1.4, 0, 5, 0, 6.4, 15.4, -2.4, 15.4, 1.4, 0, 5.4, 0, 19.4, 15.4, 10.2, 15.4,
                                   11.8, 0, 21.2, 0, 19.4, 15.4, 15.2, 15.4};
static const double CA_E_POLY[] = {0, 0, 5.2, 0, 4.6, 17, 0.4, 17, 0, 0, 11, -.6, 11.4, 4.6, 0, 3.6,
                                   0, 6.6, 9, 6, 9.2, 10.6, 0, 10.2, 0.3, 13.2, 11.2, 12.4, 11.6, 17.4, 0.4, 17};
static const double CA_AE_POLY[] = {-2.2, 17, 2.4, 17, 9, 0, 5, 0, 9.6, 0, 14.2, 0, 13.8, 17, 10, 17,
                                    5, 0, 20, -.6, 20.4, 4.6, 4.6, 3.8, 1.2, 9, 10, 9, 10, 12.4, 0.2, 12.4,
                                    13.4, 6.6, 18.2, 6.1, 18.4, 10.5, 13.4, 10.2, 13.4, 13.2, 20.2, 12.4, 20.6, 17.4, 13.4, 17};
static const double CA_M_POLY[] = {2, 0, 6.5, 0, 4.5, 13, 0, 13, 2.5, 0, 6.5, 0, 10.5, 11, 7.5, 12,
                                   12, 1, 16, 1, 10.5, 12, 7.5, 11, 12, 1, 16.5, 1, 18.5, 14, 14, 14};
static const int CA_NP4[6] = {4, 4, 4, 4, 4, 4};
/* polys scaled (x * sx, y * sy) into buf */
static const double *ca_scaled(const double *p, int n, double sx, double sy, double *buf) {
    int i;
    for (i = 0; i < n; i++) {
        buf[2 * i] = sx == 1 ? p[2 * i] : p[2 * i] * sx;
        buf[2 * i + 1] = sy == 1 ? p[2 * i + 1] : p[2 * i + 1] * sy;
    }
    return buf;
}
/* _m_from_n(fam): four slanted strokes drawn 8x and reduced */
static Map *ca_m_from_n(int fam) {
    const int W = 20, H = 17, k = 8;
    Img im = img_new(W * k, H * k), sm;
    Map *body, *r;
    double q[8];
    int i, j;
    if (g_err) return 0;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 8; j++) q[j] = CA_M_POLY[8 * i + j] * k;
        draw_polygon(&im, 4, q);
    }
    sm = resize_box(&im, W, H);
    img_free(&im);
    if (g_err) return 0;
    body = ca_body(&sm, 128);
    img_free(&sm);
    if (!body) return 0;
    r = ca_colour(body, 0, CA_FAM[fam][0], CA_FAM[fam][0]);
    map_free(&body);
    return ca_norm(r);
}
/* _s_letter(deg, fam): one thick curved stroke (two arcs), round joints, square ends */
static Map *ca_s_letter(double deg, int fam) {
    static const double ARC[2][5] = {{6, 4.6, 3.5, -20, -270}, {6, 11.6, 3.5, -90, 160}};
    const int k = 8, W = 30, H = 34, ox = 8, oy = 8, n = 40;
    double a = deg * (M_PI / 180.0),
           ca = g_cos(a),
           sa = g_sin(a),
           cx = 6,
           cy = 8.1,
           q[2 * 82],
           R = 4.4 * k / 2;
    int i, j, e, np = 0;
    Img im, sm;
    Map *body, *r;
    for (j = 0; j < 2; j++)
        for (i = 0; i <= n; i++) {
            double t = (ARC[j][3] + (double)((int)(ARC[j][4] - ARC[j][3]) * i) / n) * (M_PI / 180.0),
                   px = ARC[j][0] + ARC[j][2] * g_cos(t),
                   py = ARC[j][1] + ARC[j][2] * g_sin(t);
            q[2 * np] = ((px - cx) * ca - (py - cy) * sa + cx + ox) * k;
            q[2 * np + 1] = ((px - cx) * sa + (py - cy) * ca + cy + oy) * k;
            np++;
        }
    im = img_new(W * k, H * k);
    if (g_err) return 0;
    for (i = 0; i < np; i++) draw_ellipse(&im, q[2 * i] - R, q[2 * i + 1] - R, q[2 * i] + R, q[2 * i + 1] + R);
    for (e = 0; e < 2; e++) {           /* square ends: what lies beyond each end is cut away */
        int ei = e ? np - 1 : 0,
            fi = e ? np - 4 : 3;
        double ex = q[2 * ei], ey = q[2 * ei + 1], fx = q[2 * fi], fy = q[2 * fi + 1],
               dd = py_dist(ex, ey, fx, fy), ux, uy, B = R * 1.6, c[8];
        if (dd == 0) dd = 1;
        ux = (ex - fx) / dd;
        uy = (ey - fy) / dd;
        c[0] = ex - uy * B;
        c[1] = ey + ux * B;
        c[2] = ex + uy * B;
        c[3] = ey - ux * B;
        c[4] = ex + uy * B + ux * B;
        c[5] = ey - ux * B + uy * B;
        c[6] = ex - uy * B + ux * B;
        c[7] = ey + ux * B + uy * B;
        g_ink = 0;
        draw_polygon(&im, 4, c);
        g_ink = 255;
    }
    sm = resize_box(&im, W, H);
    img_free(&im);
    if (g_err) return 0;
    body = ca_body(&sm, 128);
    img_free(&sm);
    if (!body) return 0;
    r = ca_colour(body, 0, CA_FAM[fam][0], CA_FAM[fam][0]);
    map_free(&body);
    return ca_norm(r);
}
/* _small_c(fam): the big C at 70 % (silhouette supersampled), shaded again */
static Map *ca_small_c(int fam) {
    Map *big = ca_grid(CA_C_GRID), *body, *r;
    int x, y, x0, y0, W, H, i, j, w1, h1;
    const int k = 8;
    Img im, sm;
    if (!big) return 0;
    mbbox(big, &x0, &y0, &W, &H);
    W += 1;
    H += 1;
    im = img_new(W * k, H * k);
    if (g_err) {
        map_free(&big);
        return 0;
    }
    MFOR(big, x, y) for (i = 0; i < k; i++) for (j = 0; j < k; j++) PIX(&im, x * k + i, y * k + j) = 255;
    map_free(&big);
    w1 = py_round(W * .7);
    h1 = py_round(H * .7);
    sm = resize_box(&im, w1, h1);
    img_free(&im);
    if (g_err) return 0;
    body = ca_body(&sm, 110);
    img_free(&sm);
    if (!body) return 0;
    r = ca_colour(body, 0, CA_FAM[fam][0], CA_FAM[fam][0]);
    map_free(&body);
    return r;
}
/* _a_dots(L, fam): the cut A with two rimmed dots over its left side, the right one a pixel higher */
static Map *ca_a_dots(const Map *A, int fam) {
    static const char *const DOTS[] = {".99..99.", "9FS99FS9", "9SS99SS9", ".99..99.", 0};
    Map *a = 0, *d, *m;
    int x, y;
    if (fam >= 0 && fam != ca_family(A)) a = ca_shade(A, CA_FAM[fam][0], CA_FAM[fam][1]);
    d = ca_fill(DOTS, CF_BLUE);
    m = map_new();
    if (m && d) {
        const Map *src = a ? a : A;
        MFOR(src, x, y) mset(m, x + 2, y + 6, mget(src, x, y));
        MFOR(d, x, y) mset(m, x, y + (x < 4 ? 1 : 0), mget(d, x, y));
    }
    map_free(&a);
    map_free(&d);
    return m;
}
/* the LGRIDS: T as a silhouette, H drawn with the R's stroke (one colour) */
static const char *const CA_LG_T[] = {"##############", "##############", "##############", "##############",
                                      "##############", "....#####.....", "....#####.....", "....#####.....",
                                      "....#####.....", "....#####.....", "....#####.....", "....#####.....",
                                      "....#####.....", "....#####.....", "....#####.....", 0};
static const char *const CA_LG_H[] = {"99999...99999", "9FFS9...9FFS9", "9FFS9...9FFS9", "9FFS9...9FFS9",
                                      "9FFS9...9FFS9", "9FFS99999FFS9", "9FFFFFFFFFFS9", "9FFFFFFFFFFS9",
                                      "9FFS99999FFS9", "9FFS9...9FFS9", "9FFS9...9FFS9", "9FFS9...9FFS9",
                                      "9FFS9...9FFS9", "99999...99999", 0};
/* WORDS[lang]: letter, colour family (-1: its own), turn in degrees (clockwise), dx, dy.  Letters: cut from the disc
   A D G N O NC OC I L W ("I<": mirrored); C the big C, c the small one, R R_GRID, M _m_from_n, n the drawn N, E / AE
   / S cut paper, T H the LGRIDS, A: (A-umlaut) _a_dots; "^X": the letter over the word */
typedef struct {
    const char *ch;
    int col, rot, dx, dy;
} CaLet;
static const CaLet CA_WORDS[9][12] = {
    {{0}},
    {{"C", -1, 0, 0, 0}, {"H", CF_YELLOW, -11, 0, 0}, {"A", -1, 0, 0, 0}, {"R", -1, 0, 0, 0}, {"G", -1, 0, 0, 0},
     {"E", CF_PINK, 6, 0, 0}, {"M", CF_ORANGE, 0, 0, 0}, {"E", CF_RED, 6, 0, 0}, {"N", -1, 0, 0, 0},
     {"T", CF_BLUE, 12, -1, 0}, {0}},                                                   /* CHARGEMENT */
    {{"L", -1, 0, 0, -1}, {"A", -1, 0, 0, 0}, {"D", -1, 0, 0, 0}, {"E", CF_RED, 9, 1, 0}, {"N", -1, 0, 0, 0}, {0}},
    {{"C", -1, 0, 0, 0}, {"A", CF_YELLOW, 0, 0, 0}, {"R", -1, 0, 0, 0}, {"I", CF_ORANGE, -20, 1, 0},
     {"c", CF_GREEN, 0, 1, 0}, {"A", CF_BLUE, 0, 2, 0}, {"M", CF_PINK, 0, 1, 0}, {"E", CF_RED, 7, 0, 0},
     {"N", -1, 0, 0, 0}, {"T", CF_BLUE, 9, 0, 0}, {"OC", -1, 0, 0, 0}, {0}},            /* CARICAMENTO */
    {{"L", -1, 0, 0, -1}, {"A", -1, 0, 0, 0}, {"D", -1, 0, 0, 0}, {"E", CF_RED, 9, 1, 0}, {"N", -1, 0, 0, 0}, {0}},
    {{0}},
    {{"^A", CF_PINK, -8, 0, -3}, {"C", -1, 0, 0, 0}, {"A", CF_YELLOW, 0, 0, 0}, {"R", -1, -7, 0, 0},
     {"R", CF_GREEN, 4, 0, 0}, {"E", CF_ORANGE, -6, 0, 0}, {"G", -1, 0, 0, 0}, {"A", CF_YELLOW, 0, 0, -2},
     {"R", CF_RED, 8, 0, -3}, {0}},                                                     /* A CARREGAR */
    {{"H", CF_RED, -18, 0, 0}, {"A:", CF_GREEN, 0, -2, 0}, {"M", CF_YELLOW, 0, 0, 0}, {"T", CF_BLUE, 12, 1, 0},
     {"A", CF_PINK, 0, 0, 0}, {"R", CF_ORANGE, 6, 0, 0}, {0}},                          /* HÄMTAR */
    {{"I<", -1, 0, 0, 0}, {"n", CF_RED, -27, 0, 2}, {"D", -1, 0, 1, 0}, {"L", CF_PINK, 9, 0, 0},
     {"AE", CF_GREEN, 10, 0, 0}, {"S", CF_ORANGE, 6, 2, 0}, {"E", CF_YELLOW, 8, 0, 0}, {"R", -1, 0, 0, 0}, {0}},
};                                                                                      /* INDLÆSER */
static const char *const CA_LNAMES[] = {"O", "A", "D", "N", "G", "NC", "OC", "I", "L", "W", 0};
#define CA_MAXL 12
typedef struct {
    Map *m;
    int dy, has_dy, dx, ddy;
} CaItem;
/* Height of letter i in a word of n letters set on an arch. */
static int ca_arch(int n, int i) {
    static const int A8[8] = {11, 6, 2, 0, 0, 2, 6, 11};
    double c, top, d;
    if (n == 8) return A8[i];
    c = (n - 1) / 2.0;
    if (c == 0) return 0;
    top = 11 * (n - 1) / 7.0;
    if (top > 11) top = 11;
    d = i - c;
    return (int)(top * (d * d) / (c * c) + 0.5);
}
/* Redraws the loading screen's word in the other languages. */
static int part_cargando_loc(Out *o, const u8 *raw, size_t n, int lang) {
    static const int seeds[10][2] = {{32, 45}, {48, 45}, {60, 45}, {80, 45}, {93, 47}, {36, 9}, {51, 14}, {70, 36},
                                     {15, 42}, {58, 12}};
    Key k;
    Map *L[10] = {0};
    CaItem it[CA_MAXL], up[2];
    int ni = 0, nu = 0, i, x, y, ok = 0, W, H, gap = -2, top = 4, hmax = 0, sum = 0, xx, push = 0;
    int ox[CA_MAXL + 2], oy[CA_MAXL + 2], wd[CA_MAXL + 2], ht[CA_MAXL + 2];
    const CaLet *w;
    signed char *can = 0, *sof = 0;
    u16 *words = 0;
    memset(it, 0, sizeof it);
    memset(up, 0, sizeof up);
    if (lang < 1 || lang > 8 || lang == 5) return 0;
    if (n < 72 * 128) return 0;
    if (!page_key(&k, raw, n, 128, 0, 0, 0, 0, 256, 72)) return 0;
    ca_raw = raw;
    for (i = 0; i < 10; i++) {
        L[i] = ca_grab(seeds[i][0], seeds[i][1], i == 1 ? 1 : i == 2 ? 2 : 0);
        if (!L[i]) goto done;
    }
    if (g_err) goto done;
    for (w = CA_WORDS[lang]; w->ch; w++) {
        const char *ch = w->ch;
        int col = w->col, isup = ch[0] == '^', li = -1, mirror = 0;
        double rot = w->rot;
        Map *m = 0;
        double buf[48];
        if (isup) ch++;
        if (!strcmp(ch, "C")) m = ca_grid(CA_C_GRID);
        else if (!strcmp(ch, "c")) {
            m = ca_small_c(col >= 0 ? col : CF_RED);
            col = -1;
        } else if (!strcmp(ch, "R")) m = ca_grid(CA_R_GRID);
        else if (!strcmp(ch, "M")) {
            m = ca_m_from_n(col >= 0 ? col : CF_ORANGE);
            col = -1;
        } else if (!strcmp(ch, "n")) {
            m = ca_poly_letter(ca_scaled(CA_N_POLY, 12, .82, 1, buf), CA_NP4, 3, rot, col >= 0 ? col : CF_ORANGE);
            col = -1;
            rot = 0;
        } else if (!strcmp(ch, "E")) {
            m = ca_poly_letter(ca_scaled(CA_E_POLY, 16, 1, .93, buf), CA_NP4, 4, rot, col >= 0 ? col : CF_RED);
            col = -1;
            rot = 0;
        } else if (!strcmp(ch, "T")) {
            m = ca_sil(CA_LG_T, CA_FAM[col >= 0 ? col : CF_YELLOW][0]);
            col = -1;
        } else if (!strcmp(ch, "H")) {
            int c = col >= 0 ? col : CF_YELLOW;
            m = ca_fill(CA_LG_H, c);
            if (m) MFOR(m, x, y) {
                int v = mget(m, x, y);
                if (v == CA_FAM[c][1] && v != 9) mset(m, x, y, CA_FAM[c][0]);
            }
            col = -1;
        } else if (!strcmp(ch, "A:")) {
            m = ca_a_dots(L[1], col);
            col = -1;
        } else if (!strcmp(ch, "S")) {
            m = ca_s_letter(rot, col >= 0 ? col : CF_RED);
            col = -1;
            rot = 0;
        } else if (!strcmp(ch, "AE")) {
            m = ca_poly_letter(ca_scaled(CA_AE_POLY, 24, 1, .93, buf), CA_NP4, 6, rot, col >= 0 ? col : CF_GREEN);
            col = -1;
            rot = 0;
        } else {
            char nm[4];
            size_t l = strlen(ch);
            if (l > 2) goto done;
            memcpy(nm, ch, l + 1);
            if (l && nm[l - 1] == '<') {
                nm[l - 1] = 0;
                mirror = 1;
            }
            for (i = 0; CA_LNAMES[i]; i++) if (!strcmp(CA_LNAMES[i], nm)) li = i;
            if (li < 0) goto done;
            if (mirror) {
                int x0, y0, x1, y1;
                mbbox(L[li], &x0, &y0, &x1, &y1);
                m = map_new();
                if (m) MFOR(L[li], x, y) mset(m, x1 - x, y, mget(L[li], x, y));
            } else m = ca_copy(L[li]);
        }
        if (!m || g_err) {
            map_free(&m);
            goto done;
        }
        if (col >= 0) {
            Map *s = ca_shade(m, CA_FAM[col][0], CA_FAM[col][1]);
            map_free(&m);
            if (!(m = s)) goto done;
        }
        /* (a cut letter turned in its own colours would take _turn_px: no word has one) */
        if (rot && li >= 0 && col < 0) {
            map_free(&m);
            goto done;
        }
        m = ca_turn(m, rot, col);
        if (!m || g_err) {
            map_free(&m);
            goto done;
        }
        if (isup) {
            if (nu >= 2) {
                map_free(&m);
                goto done;
            }
            up[nu].m = m;
            up[nu].dx = w->dx;
            up[nu++].ddy = w->dy;
            continue;
        }
        if (ni >= CA_MAXL) {
            map_free(&m);
            goto done;
        }
        it[ni].m = m;
        it[ni].has_dy = !strcmp(ch, "C") && ni == 0;
        it[ni].dy = -7;
        it[ni].dx = w->dx;
        it[ni++].ddy = w->dy;
    }
    if (!ni) goto done;
    {   /* _fix_colours: no two neighbours of the same colour family */
        int prev = -1;
        for (i = 0; i < ni; i++) {
            int f = ca_family(it[i].m),
                nxt = i + 1 < ni ? ca_family(it[i + 1].m) : -1;
            if (f >= 0 && f == prev) {
                int nw = 0;
                Map *s;
                while (nw == prev || nw == nxt) nw++;
                s = ca_shade(it[i].m, CA_FAM[nw][0], CA_FAM[nw][1]);
                if (!s) goto done;
                map_free(&it[i].m);
                it[i].m = s;
                f = nw;
            }
            prev = f;
        }
    }
    for (i = 0; i < ni; i++) {
        int x0, y0, x1, y1;
        mbbox(it[i].m, &x0, &y0, &x1, &y1);
        wd[i] = x1 + 1;
        ht[i] = y1 + 1;
        if (!it[i].has_dy && ht[i] > hmax) hmax = ht[i];
        sum += wd[i];
    }
    if (g_err) goto done;
    W = 4;
    for (i = 0; i < ni; i++) W += wd[i] + gap + abs(it[i].dx);
    W += 40;
    H = 70;
    xx = py_floordiv(W - (sum + gap * (ni - 1)), 2);
    for (i = 0; i < ni; i++) {
        xx += it[i].dx;
        ox[i] = xx;
        oy[i] = top + 8 + ca_arch(ni, i) + it[i].ddy + (it[i].has_dy ? it[i].dy : hmax - ht[i]);
        xx += wd[i] + gap;
    }
    if (nu) {           /* the upper line: centred over the row (+ dx), its foot dy below the row's top */
        int x0r = 1 << 20, x1r = -(1 << 20), u, uy0 = 1 << 20;
        for (i = 0; i < ni; i++) {
            if (ox[i] < x0r) x0r = ox[i];
            if (ox[i] + wd[i] > x1r) x1r = ox[i] + wd[i];
        }
        for (u = 0; u < nu; u++) {
            int a0, b0, a1, b1, xa, xb, roof = 1 << 20;
            mbbox(up[u].m, &a0, &b0, &a1, &b1);
            wd[ni + u] = a1 + 1;
            ht[ni + u] = b1 + 1;
            xa = py_floordiv(x0r + x1r - wd[ni + u], 2) + up[u].dx;
            xb = xa + wd[ni + u];
            for (i = 0; i < ni; i++) {          /* roof(xa, xb): the row's top edge under those columns */
                int q = 1 << 20;
                MFOR(it[i].m, x, y) if (xa <= ox[i] + x && ox[i] + x < xb && y < q) q = y;
                if (q != 1 << 20 && oy[i] + q < roof) roof = oy[i] + q;
            }
            if (roof == 1 << 20) goto done;
            ox[ni + u] = xa;
            oy[ni + u] = roof + up[u].ddy - ht[ni + u];
            if (oy[ni + u] < uy0) uy0 = oy[ni + u];
        }
        push = 2 - uy0 > 0 ? 2 - uy0 : 0;
        for (i = 0; i < ni + nu; i++) oy[i] += push;
        H += push;
    }
    can = (signed char *)calloc((size_t)W * H, 1);
    sof = (signed char *)calloc((size_t)W * H, 1);
    if (!can || !sof) goto done;
    {   /* _render(its[::-1]): back to front, the upper line behind the row */
        int it2;
        for (it2 = ni + nu - 1; it2 >= 0; it2--) {
            const Map *m = it2 < ni ? it[it2].m : up[it2 - ni].m;
            int kk, dx, dy;
            MFOR(m, x, y) for (kk = 0; kk <= 3; kk++) for (dx = -1; dx <= 1; dx++) for (dy = -1; dy <= 1; dy++) {
                int cx = ox[it2] + x + dx - py_floordiv(kk + 1, 3),
                    cy = oy[it2] + y + dy + kk;
                if (cx >= 0 && cx < W && cy >= 0 && cy < H) can[cy * W + cx] = 2;
            }
            MFOR(m, x, y) {
                int cx = ox[it2] + x,
                    cy = oy[it2] + y;
                if (cx >= 0 && cx < W && cy >= 0 && cy < H) can[cy * W + cx] = (signed char)mget(m, x, y);
            }
        }
    }
    memcpy(sof, can, (size_t)W * H);
    for (y = 0; y < H; y++) for (x = 0; x < W; x++) {
        int nb = 0;
        if (can[y * W + x] != 2) continue;
        nb += x + 1 < W && can[y * W + x + 1];
        nb += x > 0 && can[y * W + x - 1];
        nb += y + 1 < H && can[(y + 1) * W + x];
        nb += y > 0 && can[(y - 1) * W + x];
        if (nb <= 2) sof[y * W + x] = 3;
        else if (nb == 3 && !(y + 1 < H && can[(y + 1) * W + x])) sof[y * W + x] = 10;
    }
    {
        int x0 = W, y0 = H, x1 = -1, y1 = -1, ww, hh;
        for (y = 0; y < H; y++) for (x = 0; x < W; x++) if (sof[y * W + x]) {
            if (x < x0) x0 = x;
            if (x > x1) x1 = x;
            if (y < y0) y0 = y;
            if (y > y1) y1 = y;
        }
        if (x1 < 0) goto done;
        ww = (x1 - x0 + 1 + 3) / 4 * 4;
        hh = y1 - y0 + 1;
        words = (u16 *)malloc(sizeof(u16) * (ww / 4) * hh);
        if (!words) goto done;
        for (y = 0; y < hh; y++) for (x = 0; x < ww; x += 4) {
            int q[4], j;
            for (j = 0; j < 4; j++) {
                int sx = x0 + x + j,
                    sy = y0 + y;
                q[j] = sx < W && sy < H ? sof[sy * W + sx] : 0;
            }
            words[y * (ww / 4) + x / 4] = (u16)(q[0] | q[1] << 4 | q[2] << 8 | q[3] << 12);
        }
        out_rect(o, 0, 72, ww / 4, hh, words, &k);
    }
    ok = 1;
done:
    free(words);
    free(can);
    free(sof);
    for (i = 0; i < CA_MAXL; i++) map_free(&it[i].m);
    for (i = 0; i < 2; i++) map_free(&up[i].m);
    for (i = 0; i < 10; i++) map_free(&L[i]);
    return ok;
}

/* ================================================================== VUELVE A INTENTARLO (tryagain.py) */
#define TA_S 8
static const u8 *ta_page;
/* Reads a pixel of the "try again" picture. */
static int ta_px(int x, int y) { return (ta_page[y * 128 + (x >> 1)] >> (4 * (x & 1))) & 15; }
/* Tells whether a colour number is the letters' highlight. */
static int ta_hl(int v) { return v == 13 || v == 15; }
enum { F_RED, F_YELLOW, F_ORANGE, F_PINK, F_GREEN, F_BLUE };
static const int TA_FAM[6][2] = {{8, 9}, {5, 4}, {4, 14}, {1, 10}, {6, 11}, {7, 12}};
/* comps(): 8-connected components of the non-zero pixels of a rect, in discovery order (maps of value 1) */
static int ta_comps(int x0, int y0, int w, int h, Map **out, int max) {
    Map *seen = map_new();
    int n = 0,
        x,
        y,
        *st = (int *)malloc(sizeof(int) * 2 * (w * h * 9 + 8));
    if (!seen || !st) {
        free(st);
        map_free(&seen);
        g_err = 1;
        return 0;
    }
    for (y = y0; y < y0 + h; y++) for (x = x0; x < x0 + w; x++) {
        int sp = 0;
        Map *c;
        if (!ta_px(x, y) || mhas(seen, x, y)) continue;
        if (n >= max || !(c = map_new())) {
            g_err = 1;
            break;
        }
        st[sp++] = x;
        st[sp++] = y;
        mset(seen, x, y, 1);
        while (sp) {
            int b = st[--sp],
                a = st[--sp],
                dx,
                dy;
            mset(c, a, b, 1);
            for (dx = -1; dx <= 1; dx++) for (dy = -1; dy <= 1; dy++) {
                int px = a + dx,
                    py = b + dy;
                if (px >= x0 && px < x0 + w && py >= y0 && py < y0 + h && !mhas(seen, px, py) && ta_px(px, py)) {
                    mset(seen, px, py, 1);
                    st[sp++] = px;
                    st[sp++] = py;
                }
            }
        }
        out[n++] = c;
    }
    free(st);
    map_free(&seen);
    return n;
}
/* cut(c, keep) with y made relative to `top`: keep 0 all, 1 T rule, 2 R rule */
static Map *ta_cut(const Map *c, int keep, int top) {
    Map *m = map_new(),
        *res;
    int x,
        y,
        x0 = 1 << 20;
    if (!m) return 0;
    MFOR(c, x, y) {
        int v = ta_px(x, y),
            t = v == 8 || v == 9 || (ta_hl(v) && x <= 198);
        if (keep == 0 || (keep == 1 && t) || (keep == 2 && !t)) {
            mset(m, x, y, v);
            if (x < x0) x0 = x;
        }
    }
    if (x0 == 1 << 20) {
        g_err = 1;
        map_free(&m);
        return 0;
    }
    res = map_shift(m, -x0, -top);
    map_free(&m);
    return res;
}
/* Counts the pixels of a map. */
static int ta_count(const Map *m) {
    int x, y, n = 0;
    MFOR(m, x, y) n++;
    return n;
}
/* Leftmost column of a map. */
static int ta_minx(const Map *m) {
    int x,
        y,
        b = 1 << 20;
    MFOR(m, x, y) if (x < b) b = x;
    return b;
}
/* Recolours a letter to another colour family. */
static Map *ta_recolour(const Map *m, int fam) {
    int cnt[16] = {0},
        x,
        y,
        fill = -1,
        c,
        f = TA_FAM[fam][0],
        s = TA_FAM[fam][1],
        hl = fam == F_BLUE ? 15 : 13;
    Map *o;
    MFOR(m, x, y) {
        int v = mget(m, x, y);
        if (!ta_hl(v)) cnt[v]++;
    }
    for (c = 0; c < 16; c++) if (cnt[c] && (fill < 0 || cnt[c] > cnt[fill])) fill = c;
    if (fill < 0) {
        g_err = 1;
        return 0;
    }
    o = map_new();
    if (o) MFOR(m, x, y) {
        int v = mget(m, x, y);
        mset(o, x, y, ta_hl(v) ? hl : v == fill ? f : s);
    }
    return o;
}
/* G: letter skeletons (stroke centres, box ~ w x 10); a stroke is a list of points ending with TA_END */
#define TA_END 1e9
typedef struct {
    char ch;              /* 'p': the P at full height (G['p']) */
    int w, h;
    double pts[40];       /* strokes one after another, each closed by TA_END, TA_END; the glyph by a second TA_END */
} TaGlyph;
static const TaGlyph TA_G[] = {
    {'V', 8, 10, {0, 0, 1.2, 4.5, 3.6, 9.4, TA_END, TA_END, 3.6, 9.4, 5.6, 4.8, 7.4, 0.2, TA_END, TA_END, TA_END}},
    {'U', 7, 10, {0, 0, 0.1, 6.8, 1.6, 9.4, 3.8, 9.8, 5.8, 8.8, 6.5, 6, 6.6, 0, TA_END, TA_END, TA_END}},
    {'E', 6, 10, {5.8, 0.2, 0.4, 0, 0, 4.6, 0.2, 9.6, 6, 9.8, TA_END, TA_END, 0.2, 4.8, 4.6, 4.6, TA_END, TA_END, TA_END}},
    {'L', 6, 10, {0.2, 0, 0, 5, 0.4, 9.6, 5.6, 9.8, TA_END, TA_END, TA_END}},
    {'O', 7, 10, {3.6, 0, 6.4, 1.2, 7.2, 5, 6.2, 8.8, 3.4, 9.9, 0.8, 8.6, 0, 4.6, 1.0, 1.0, 3.6, 0, TA_END, TA_END, TA_END}},
    /* the letters the other PAL languages need */
    {'S', 7, 10, {6, 0.8, 3.5, 0, 0.8, 0.8, 0.3, 2.6, 1.8, 4.2, 4.8, 5.4, 6.4, 7.2, 5.6, 9.2, 3, 9.9, 0.2, 9,
                  TA_END, TA_END, TA_END}},
    {'C', 7, 10, {6.6, 0.8, 3.8, 0, 1.0, 1.0, 0, 4.8, 0.9, 8.6, 3.6, 9.9, 6.6, 9.0, TA_END, TA_END, TA_END}},
    {'H', 7, 10, {0.2, 0, 0, 5, 0.2, 9.8, TA_END, TA_END, 6.4, 0, 6.6, 5, 6.4, 9.8, TA_END, TA_END, 0.2, 4.8, 6.4, 4.8,
                  TA_END, TA_END, TA_END}},
    {'M', 10, 10, {0, 9.8, 0.6, 0.2, 5, 8.2, 9.4, 0.2, 10, 9.8, TA_END, TA_END, TA_END}},
    {'N', 8, 11, {0.2, 11, 0, 0.2, 7.6, 10.8, 7.8, 0, TA_END, TA_END, TA_END}},
    {'P', 7, 10, {0.2, 9.8, 0, 4.8, 0.2, 0, 4.4, 0.2, 6.2, 1.6, 6, 3.6, 4.2, 5, 0.4, 5, TA_END, TA_END, TA_END}},
    {'p', 7, 10, {0.2, 9.8, 0, 4.8, 0.2, 0, 4.4, 0.2, 6.2, 1.6, 6, 3.6, 4.2, 5, 0.4, 5, TA_END, TA_END, TA_END}},
    {'D', 7, 10, {0.2, 0, 0, 5, 0.2, 9.8, 3.6, 9.8, 6.2, 8, 6.8, 5, 6, 1.8, 3.6, 0, 0.2, 0, TA_END, TA_END, TA_END}},
    {'W', 9, 10, {0, 0, 1.6, 9.6, 4.5, 2.6, 7.4, 9.6, 9, 0, TA_END, TA_END, TA_END}},
    {'B', 8, 11, {0.2, 10.6, 0, 5, 0.2, 0, 4.4, 0.2, 6, 1.6, 5.6, 3.8, 3.8, 5, 0.4, 5, TA_END, TA_END,
                  3.8, 5, 6.6, 6, 7, 8.6, 5, 10.6, 0.2, 10.6, TA_END, TA_END, TA_END}},
    {'F', 6, 10, {5.8, 0.2, 0.4, 0, 0, 4.6, 0.2, 9.8, TA_END, TA_END, 0.2, 4.8, 4.6, 4.6, TA_END, TA_END, TA_END}},
    {'K', 7, 10, {0.2, 0, 0, 5, 0.2, 9.8, TA_END, TA_END, 6.2, 0, 0.6, 5.4, TA_END, TA_END, 2.4, 4.2, 6.6, 9.8,
                  TA_END, TA_END, TA_END}},
    {0, 0, 0, {TA_END}}};
/* (G's J, P2, B2 and the Ó accent belong to the Polish draft of tools/gfx_preview: no LINES entry uses them) */
#define TA_MAXST 6
#define TA_MAXPT 12
typedef struct {
    double p[TA_MAXST][2 * TA_MAXPT];
    int n[TA_MAXST], nst, w, h;
} TaShape;
/* Finds the strokes of a letter. */
static const TaGlyph *ta_g(char ch) {
    int i;
    for (i = 0; TA_G[i].ch; i++) if (TA_G[i].ch == ch) return &TA_G[i];
    g_err = 1;
    return 0;
}
/* Adds a letter's strokes, scaled and moved, to a shape. */
static int ta_add_strokes(TaShape *s, const double *p, double sx, double sy, double lift, double k) {
    while (p[0] != TA_END) {
        int n = 0;
        if (s->nst >= TA_MAXST) return g_err = 1, 0;
        for (; p[0] != TA_END; p += 2) {
            if (n >= TA_MAXPT) return g_err = 1, 0;
            s->p[s->nst][2 * n] = p[0] * sx;
            s->p[s->nst][2 * n + 1] = (p[1] * sy + lift) * k;
            n++;
        }
        p += 2;
        s->n[s->nst++] = n;
    }
    return 1;
}
/* glyph(ch) and letter()'s scaling: 'o' = O-umlaut, 'e' = E-acute, '0' = O with a stroke (the Scandinavian O) */
static int ta_shape(char ch, TaShape *s) {
    int full = ch == 'E' || ch == 'e' || ch == 'F' || ch == 'p';
    double k = full ? 1 : .85;
    const TaGlyph *g;
    s->nst = 0;
    if (ch == '0') {                              /* the O crossed by a slash */
        double w, h, sl[7];
        if (!(g = ta_g('O')) || !ta_add_strokes(s, g->pts, 1.2, 1.2, 0, k)) return 0;
        w = g->w * 1.2;
        h = g->h * 1.2;
        sl[0] = w + 1.2;
        sl[1] = -1.4;
        sl[2] = -1.2;
        sl[3] = h + 1.4;
        sl[4] = sl[5] = sl[6] = TA_END;
        if (!ta_add_strokes(s, sl, 1, 1, 0, k)) return 0;
        s->w = (int)(w + .5);
        s->h = py_round((int)(h + .5) * k);
        return 1;
    }
    if (ch == 'o' || ch == 'e') {                 /* the letter lower, the accent strokes over it */
        static const double DOTS[] = {0.9, 0.2, 1.6, 0.2, TA_END, TA_END, 5.6, 0.2, 6.3, 0.2, TA_END, TA_END, TA_END},
                            ACUTE[] = {2.6, 1.4, 4.8, 0, TA_END, TA_END, TA_END};
        double sy = ch == 'o' ? .8 : 1,
               lift = ch == 'e' ? 5.2 : 4.6,
               h;
        if (!(g = ta_g(ch == 'o' ? 'O' : 'E'))) return 0;
        h = ch == 'o' ? g->h * .8 : g->h;
        if (!ta_add_strokes(s, g->pts, 1, sy, lift, k) || !ta_add_strokes(s, ch == 'o' ? DOTS : ACUTE, 1, 1, 0, k))
            return 0;
        s->w = g->w;
        s->h = py_round((h + lift) * k);
        return 1;
    }
    if (!(g = ta_g(ch)) || !ta_add_strokes(s, g->pts, 1, 1, 0, k)) return 0;
    s->w = g->w;
    s->h = py_round(g->h * k);
    return 1;
}
/* render(): the body as a CPython set (its iteration order drives colour()'s random draws).  flat: each stroke on
   its own layer, its open ends cut square (ImageChops.lighter puts the layers together) */
static int ta_render(const TaShape *g, double rot, int seed, double wid, int flat, PySet *res) {
    int w = g->w,
        h = g->h,
        W = (w + 6) * TA_S,
        H = (h + 6) * TA_S,
        s,
        i,
        kk,
        x,
        y,
        pass;
    double cx = w / 2.0,
           cy = h / 2.0,
           ca = g_cos(rot * (M_PI / 180.0)),
           sa = g_sin(rot * (M_PI / 180.0));
    PyRand rnd;
    Img im, small;
    PySet m;
    Map *mm;
    pr_seed(&rnd, (u32)seed);
    im = img_new(W, H);
    if (g_err) return 0;
    for (s = 0; s < g->nst; s++) {
        double sw = wid * pr_uniform(&rnd, .9, 1.12),
               pts[2 * TA_MAXPT];
        int np = g->n[s];
        Img main = {0, 0, 0};
        for (i = 0; i < np; i++) {
            double tx, ty;
            tx = g->p[s][2 * i] + pr_uniform(&rnd, -.35, .35) - cx;
            ty = g->p[s][2 * i + 1] + pr_uniform(&rnd, -.35, .35) - cy;
            pts[2 * i] = (tx * ca - ty * sa + cx + 3) * TA_S;
            pts[2 * i + 1] = (tx * sa + ty * ca + cy + 3) * TA_S;
        }
        if (flat) {
            main = im;
            im = img_new(W, H);
            if (g_err) {
                img_free(&main);
                return 0;
            }
            if (py_dist(pts[0], pts[1], pts[2 * np - 2], pts[2 * np - 1]) > 1.5 * TA_S) {
                int e;
                for (e = 0; e < 2; e++) {
                    int a = e ? np - 1 : 0,
                        b = e ? np - 2 : 1;
                    double d = py_dist(pts[2 * a], pts[2 * a + 1], pts[2 * b], pts[2 * b + 1]),
                           ex = sw * TA_S * .42,
                           nx,
                           ny;
                    if (d == 0) d = 1;
                    nx = pts[2 * a] + (pts[2 * a] - pts[2 * b]) / d * ex;
                    ny = pts[2 * a + 1] + (pts[2 * a + 1] - pts[2 * b + 1]) / d * ex;
                    pts[2 * a] = nx;
                    pts[2 * a + 1] = ny;
                }
            }
        }
        for (i = 0; i + 1 < np; i++) {
            double ax = pts[2 * i],
                   ay = pts[2 * i + 1],
                   bx = pts[2 * i + 2],
                   by = pts[2 * i + 3];
            int n = (int)(py_dist(ax, ay, bx, by) / TA_S * 2);
            if (n < 2) n = 2;
            for (kk = 0; kk <= n; kk++) {
                double t = (double)kk / n,
                       ex = ax + (bx - ax) * t,
                       ey = ay + (by - ay) * t;
                double r = sw * TA_S / 2 * (1 + .12 * g_sin(t * 5 + seed));
                draw_ellipse(&im, ex - r, ey - r, ex + r, ey + r);
            }
        }
        if (flat) {
            if (py_dist(pts[0], pts[1], pts[2 * np - 2], pts[2 * np - 1]) > 1.5 * TA_S) {
                double R = sw * TA_S * .75,
                       E[2][2],
                       Q[2][2];
                int e;
                E[0][0] = pts[0];
                E[0][1] = pts[1];
                Q[0][0] = pts[2];
                Q[0][1] = pts[3];
                E[1][0] = pts[2 * np - 2];
                E[1][1] = pts[2 * np - 1];
                Q[1][0] = pts[2 * np - 4];
                Q[1][1] = pts[2 * np - 3];
                for (e = 0; e < 2; e++) {
                    /* rest: pts[3:] for the first end, pts[:-3] for the last */
                    int r0 = e ? 0 : 3,
                        r1 = e ? np - 3 : np,
                        rr,
                        near = 0;
                    double d, ux, uy, q[8];
                    for (rr = r0; rr < r1; rr++)
                        if (py_dist(E[e][0], E[e][1], pts[2 * rr], pts[2 * rr + 1]) < R * 1.5) near = 1;
                    if (near) continue;
                    d = py_dist(E[e][0], E[e][1], Q[e][0], Q[e][1]);
                    if (d == 0) d = 1;
                    ux = (E[e][0] - Q[e][0]) / d;
                    uy = (E[e][1] - Q[e][1]) / d;
                    q[0] = E[e][0] - uy * R;
                    q[1] = E[e][1] + ux * R;
                    q[2] = E[e][0] + uy * R;
                    q[3] = E[e][1] - ux * R;
                    q[4] = E[e][0] + uy * R + ux * R;
                    q[5] = E[e][1] - ux * R + uy * R;
                    q[6] = E[e][0] - uy * R + ux * R;
                    q[7] = E[e][1] + ux * R + uy * R;
                    g_ink = 0;
                    draw_polygon(&im, 4, q);
                    g_ink = 255;
                }
            }
            for (i = 0; i < W * H; i++) if (main.p[i] > im.p[i]) im.p[i] = main.p[i];
            img_free(&main);
        }
    }
    small = resize_box(&im, w + 6, h + 6);
    img_free(&im);
    if (g_err) return 0;
    ps_init(&m);
    mm = map_new();
    for (y = 0; y < h + 6; y++) for (x = 0; x < w + 6; x++) if (PIX(&small, x, y) >= 128) {
        ps_add(&m, x, y);
        mset(mm, x, y, 1);
    }
    img_free(&small);
    for (pass = 0; pass < 2 && !g_err; pass++) {
        PySet n2, add;
        Map *nm = map_new();
        uint64_t e;
        int x0 = 1 << 20,
            x1 = -(1 << 20),
            y0 = 1 << 20,
            y1 = -(1 << 20);
        ps_init(&n2);
        for (e = 0; e <= m.mask && nm; e++) if (m.t[e].used && n4(mm, m.t[e].x, m.t[e].y) >= 2) {
            ps_add(&n2, m.t[e].x, m.t[e].y);
            mset(nm, m.t[e].x, m.t[e].y, 1);
        }
        ps_free(&m);
        map_free(&mm);
        m = n2;
        mm = nm;
        if (!m.used) {
            g_err = 1;
            break;
        }
        for (e = 0; e <= m.mask; e++) if (m.t[e].used) {
            if (m.t[e].x < x0) x0 = m.t[e].x;
            if (m.t[e].x > x1) x1 = m.t[e].x;
            if (m.t[e].y < y0) y0 = m.t[e].y;
            if (m.t[e].y > y1) y1 = m.t[e].y;
        }
        ps_init(&add);
        for (x = x0; x <= x1; x++) for (y = y0; y <= y1; y++) if (!mhas(mm, x, y) && n4(mm, x, y) >= 4)
            ps_add(&add, x, y);
        ps_merge(&m, &add);
        for (e = 0; e <= add.mask; e++) if (add.t[e].used) mset(mm, add.t[e].x, add.t[e].y, 1);
        ps_free(&add);
    }
    if (!g_err) {
        uint64_t e;
        int x0 = 1 << 20,
            y0 = 1 << 20;
        for (e = 0; e <= m.mask; e++) if (m.t[e].used) {
            if (m.t[e].x < x0) x0 = m.t[e].x;
            if (m.t[e].y < y0) y0 = m.t[e].y;
        }
        ps_init(res);
        for (e = 0; e <= m.mask; e++) if (m.t[e].used) ps_add(res, m.t[e].x - x0, m.t[e].y - y0);
    }
    ps_free(&m);
    map_free(&mm);
    return !g_err;
}
/* Draws a letter of the "try again" screen from its strokes; flat leaves out the shading. */
static Map *ta_letter_f(char ch, int fam, int seed, double rot, int dy, double wid, int flat) {
    TaShape g;
    int x,
        y,
        hgt = 0;
    int f = TA_FAM[fam][0],
        s = TA_FAM[fam][1],
        hl = fam == F_BLUE ? 15 : 13;
    uint64_t e;
    PySet body;
    Map *bm, *m, *res;
    PyRand rnd;
    if (!ta_shape(ch, &g) || !ta_render(&g, rot, seed, wid, flat, &body)) return 0;
    bm = map_new();
    m = map_new();
    if (!bm || !m) {
        ps_free(&body);
        map_free(&bm);
        map_free(&m);
        return 0;
    }
    for (e = 0; e <= body.mask; e++) if (body.t[e].used) {
        mset(bm, body.t[e].x, body.t[e].y, 1);
        if (body.t[e].y + 1 > hgt) hgt = body.t[e].y + 1;
    }
    pr_seed(&rnd, (u32)seed);
    for (e = 0; e <= body.mask; e++) if (body.t[e].used) {
        int bx = body.t[e].x,
            by = body.t[e].y,
            v;
        int left = !mhas(bm, bx - 1, by),
            below = !mhas(bm, bx, by + 1),
            right = !mhas(bm, bx + 1, by);
        if (left && pr_random(&rnd) < .8) v = s;
        else if (below && (left || right || pr_random(&rnd) < .5)) v = s;
        else v = f;
        mset(m, bx, by, v);
    }
    ps_free(&body);
    for (y = 1; y <= (int)(hgt * .55); y++) {
        int xs[4], nx = 0;
        for (x = -MOFF; x < MAPN - MOFF && nx < 4; x++) if (mhas(bm, x, y)) xs[nx++] = x;
        if (nx >= 3 && xs[1] == xs[0] + 1 && xs[2] == xs[0] + 2) {
            mset(m, xs[0] + 1, y, hl);
            if (y == 2 && nx >= 4 && xs[3] == xs[0] + 3) mset(m, xs[0] + 2, y, hl);
        }
    }
    map_free(&bm);
    res = map_shift(m, 0, dy);
    map_free(&m);
    return res;
}
/* Draws a letter of the "try again" screen from its strokes. */
static Map *ta_letter(char ch, int fam, int seed, double rot, int dy, double wid) {
    return ta_letter_f(ch, fam, seed, rot, dy, wid, 0);
}
/* kern(): letters left to right, each as far left as `gap` empty pixels to what is placed allow (0 = the space) */
static Map *ta_kern(Map *const *row, int n, int gap, int space, int dy0, int dy1) {
    Map *out = map_new(),
        *occ = map_new();
    int i, x = 0, sp = 0, any = 0, maxx = 0, a, b, dx, dy;
    if (!out || !occ) {
        map_free(&out);
        map_free(&occ);
        return 0;
    }
    for (i = 0; i < n && !g_err; i++) {
        const Map *m = row[i];
        int ox, lo, hit;
        if (!m) {
            sp = maxx + 1 + space;
            continue;
        }
        memset(occ->v, -1, sizeof occ->v);
        MFOR(out, a, b) for (dx = -gap; dx <= gap; dx++) for (dy = dy0; dy <= dy1; dy++) mset(occ, a + dx, b + dy, 1);
        lo = any ? maxx - 12 : 0;
        ox = lo;
        if (x - 6 > ox) ox = x - 6;
        if (sp > ox) ox = sp;
        do {
            hit = 0;
            MFOR(m, a, b) if (mhas(occ, a + ox, b)) {
                hit = 1;
                break;
            }
            if (hit) ox++;
        } while (hit && !g_err && ox < MAPN);
        MFOR(m, a, b) {
            mset(out, a + ox, b, mget(m, a, b));
            if (!any || a + ox > maxx) maxx = a + ox;
            any = 1;
        }
        x = ox + 1;
    }
    map_free(&occ);
    return out;
}
/* LINES[lang] of tryagain.py: the two lines (the second may be empty).  kind 'c': a letter cut from the original
   (recoloured to fam when fam >= 0), 'd': a drawn one (glyph(), its strokes ending flat), ' ': a space, 0: end */
enum { LT, LR, LY, LA1, LG, LA2, LI, LN };
typedef struct {
    char kind, ch;          /* ch: the drawn letter (ta_shape's code), or the cut one's L index */
    signed char fam;
    int seed, rot, dy;
    double wid;
} TaItem;
#define TC(l, f) {'c', l, f, 0, 0, 0, 0}
#define TD(c, f, s, r, d, w) {'d', c, f, s, r, d, w}
#define TS {' ', 0, -1, 0, 0, 0, 0}
#define TEND {0, 0, -1, 0, 0, 0, 0}
static const TaItem TA_LINES[9][2][12] = {
    {{TEND}, {TEND}},
    {{TC(LR, F_RED), TD('e', F_YELLOW, 31, -5, 0, 3.0), TD('E', F_GREEN, 33, 4, 1, 3.0), TD('S', F_PINK, 35, -6, 2, 3.0),
      TD('S', F_ORANGE, 35, -2, 1, 3.0), TC(LA1, F_BLUE), TC(LY, -1), TD('E', F_RED, 39, 6, 1, 3.0), TC(LR, F_GREEN), TEND},
     {TEND}},
    {{TD('N', F_BLUE, 40, -5, 1, 3.3), TD('O', F_ORANGE, 41, 6, 2, 3.7), TD('C', F_PINK, 43, -5, 1, 3.7),
      TD('H', F_RED, 45, 4, 2, 3.7), TEND},
     {TD('E', F_YELLOW, 47, -4, 2, 3.0), TC(LI, -1), TD('N', F_RED, 48, 5, 2, 3.3), TD('M', F_GREEN, 49, -4, 2, 2.6),
      TC(LA2, -1), TD('L', F_ORANGE, 51, -6, 2, 3.7), TEND}},
    {{TD('P', F_PINK, 53, -5, 1, 3.0), TC(LR, F_GREEN), TD('O', F_ORANGE, 55, 6, 2, 3.7), TD('V', F_BLUE, 57, -4, 1, 3.7),
      TC(LA1, -1), TEND},
     {TD('D', F_YELLOW, 59, 5, 2, 3.0), TC(LI, -1), TS, TD('N', F_BLUE, 60, 4, 2, 3.3), TD('U', F_PINK, 61, -5, 2, 3.7),
      TD('O', F_GREEN, 63, 7, 2, 3.7), TD('V', F_RED, 65, -4, 2, 3.7), TD('O', F_BLUE, 67, 5, 2, 3.7), TEND}},
    {{TD('O', F_ORANGE, 69, 6, 1, 3.7), TD('P', F_PINK, 71, -5, 1, 3.0), TD('N', F_GREEN, 72, 4, 1, 3.3), TC(LI, -1),
      TD('E', F_RED, 73, 4, 1, 3.0), TD('U', F_YELLOW, 75, -6, 2, 3.7), TD('W', F_BLUE, 77, 5, 1, 2.7), TEND},
     {TD('P', F_GREEN, 79, -4, 2, 3.0), TC(LR, F_RED), TD('O', F_YELLOW, 81, 6, 2, 3.7), TD('B', F_PINK, 83, -5, 2, 2.5),
      TD('E', F_ORANGE, 85, 4, 2, 3.0), TC(LR, -1), TD('E', F_BLUE, 87, -5, 2, 3.0), TD('N', F_GREEN, 88, 5, 2, 3.3), TEND}},
    {{TEND}, {TEND}},
    {{TC(LT, -1), TD('E', F_YELLOW, 89, 5, 1, 3.0), TD('N', F_PINK, 90, -4, 1, 3.3), TC(LT, F_BLUE), TC(LA1, -1),
      TC(LR, F_GREEN), TEND},
     {TD('D', F_ORANGE, 91, -5, 2, 3.0), TD('E', F_RED, 93, 4, 2, 3.0), TS, TD('N', F_BLUE, 94, 4, 2, 3.3),
      TD('O', F_PINK, 95, -6, 2, 3.7), TD('V', F_GREEN, 97, 5, 2, 3.7), TD('O', F_BLUE, 99, -4, 2, 3.7), TEND}},
    {{TD('F', F_PINK, 11, -4, 1, 3.0), TD('o', F_GREEN, 107, -4, 0, 2.9), TC(LR, F_RED), TD('S', F_YELLOW, 35, -6, 1, 3.0),
      TD('o', F_BLUE, 107, 4, 0, 2.9), TD('K', F_ORANGE, 109, -6, 1, 3.7), TEND},
     {TC(LI, -1), TC(LG, -1), TD('E', F_PINK, 11, -4, 0, 3.0), TD('N', F_BLUE, 112, 4, 1, 3.3), TEND}},
    {{TD('p', F_YELLOW, 11, -4, 1, 2.8), TC(LR, F_PINK), TD('0', F_GREEN, 115, 6, 0, 2.4), TD('V', F_BLUE, 117, -4, 1, 3.7),
      TEND},
     {TC(LI, -1), TC(LG, -1), TD('E', F_ORANGE, 11, -4, 0, 3.0), TD('N', F_BLUE, 120, 4, 2, 3.3), TEND}},
};
/* Redraws the "try again" screen's words in another language. */
static int part_tryagain(Out *o, const u8 *page, size_t n, int lang) {
    Key k;
    Map *t1[16], *t2[16], *L[8] = {0}, *l1[12] = {0}, *l2[12] = {0}, *r1 = 0, *r2 = 0;
    int own1[12] = {0}, own2[12] = {0};
    int n1 = 0, n2 = 0, c1 = 0, c2 = 0, i, ok = 0, big = 0, W, x, y, x0, yo1, yo2 = 0;
    u16 *words = 0;
    u8 g[32][256];
    if (lang < 1 || lang > 8) return 0;
    if (n < 32768) return 0;
    if (!page_key(&k, page, n, 128, 256, 256, 184, 192, 56, 32)) return 0;
    ta_page = page;
    n1 = ta_comps(184, 192, 40, 16, t1, 16);
    n2 = ta_comps(184, 208, 56, 16, t2, 16);
    if (g_err || n1 < 2 || n2 != 5) goto done;
    for (i = 1; i < n1; i++) if (ta_count(t1[i]) > ta_count(t1[big])) big = i;
    L[LT] = ta_cut(t1[big], 1, 192);
    L[LR] = ta_cut(t1[big], 2, 192);
    L[LY] = ta_cut(t1[big == 0 ? 1 : 0], 0, 192);
    {   int ord[5] = {0, 1, 2, 3, 4}, a, b;      /* sorted by min x (stable) */
        for (a = 1; a < 5; a++) for (b = a; b > 0 && ta_minx(t2[ord[b - 1]]) > ta_minx(t2[ord[b]]); b--) {
            int t = ord[b];
            ord[b] = ord[b - 1];
            ord[b - 1] = t;
        }
        for (a = 0; a < 5; a++) L[LA1 + a] = ta_cut(t2[ord[a]], 0, 208);
    }
    if (g_err) goto done;
    if (lang == 5) {
        l1[0] = ta_letter('V', F_PINK, 3, -6, 1, 3.7);
        l1[1] = ta_letter('U', F_GREEN, 7, 5, 2, 3.7);
        l1[2] = ta_letter('E', F_YELLOW, 11, -4, 1, 3.0);
        l1[3] = ta_letter('L', F_ORANGE, 5, 7, 2, 3.7);
        l1[4] = ta_letter('V', F_BLUE, 9, 4, 1, 3.7);
        l1[5] = ta_letter('E', F_RED, 13, -6, 2, 3.0);
        l1[6] = 0;
        l1[7] = ta_recolour(L[LA1], F_PINK);
        for (i = 0; i < 8; i++) own1[i] = 1;
        l2[0] = L[LI];
        l2[1] = L[LN];
        l2[2] = L[LT];
        l2[3] = ta_letter('E', F_YELLOW, 21, 5, 2, 3.0);
        l2[4] = ta_recolour(L[LN], F_GREEN);
        l2[5] = ta_recolour(L[LT], F_PINK);
        l2[6] = L[LA2];
        l2[7] = ta_recolour(L[LR], F_RED);
        l2[8] = ta_letter('L', F_BLUE, 23, -5, 2, 3.7);
        l2[9] = ta_letter('O', F_ORANGE, 29, 8, 2, 3.7);
        own2[3] = own2[4] = own2[5] = own2[7] = own2[8] = own2[9] = 1;
        c1 = 8;
        c2 = 10;
        if (g_err) goto done;
        for (i = 0; i < 8; i++) if (i != 6 && !l1[i]) goto done;
        for (i = 0; i < 10; i++) if (!l2[i]) goto done;
    } else {
        int ln;
        for (ln = 0; ln < 2; ln++) {
            const TaItem *it = TA_LINES[lang][ln];
            Map **l = ln ? l2 : l1;
            int *own = ln ? own2 : own1,
                *cnt = ln ? &c2 : &c1;
            for (; it->kind; it++) {
                Map *m = 0;
                if (it->kind == 'c') {
                    if (it->fam >= 0) {
                        m = ta_recolour(L[(int)it->ch], it->fam);
                        own[*cnt] = 1;
                    } else m = L[(int)it->ch];
                } else if (it->kind == 'd') {
                    m = ta_letter_f(it->ch, it->fam, it->seed, it->rot, it->dy, it->wid, 1);
                    own[*cnt] = 1;
                }
                if (it->kind != ' ' && !m) goto done;
                l[(*cnt)++] = m;
            }
        }
        if (g_err || !c1) goto done;
    }
    r1 = ta_kern(l1, c1, 1, 5, -1, 1);
    if (c2) r2 = ta_kern(l2, c2, 1, 5, 0, 0);
    if (g_err || !r1 || (c2 && !r2)) goto done;
    {
        int w1, w2 = 0, t1y, t2y = 0, b1y, b2y = 0, rr;
        mbbox(r1, &x0, &t1y, &w1, &b1y);
        w1 += 1;
        if (r2) {
            mbbox(r2, &x0, &t2y, &w2, &b2y);
            w2 += 1;
        }
        W = (w1 > w2 ? w1 : w2) + 2 + 3;
        W = py_floordiv(W, 4) * 4;
        if (W < 112) W = 112;
        if (W > 256) goto done;
        if (!r2) yo1 = py_floordiv(32 - (b1y - t1y + 1), 2) - t1y;     /* one line: centred vertically */
        else if (lang == 5) {
            yo1 = 1 - t1y;
            yo2 = 17 - t2y;
        } else {                                  /* two lines, the first one's accents allowed above its letters */
            yo1 = 0 - t1y;
            yo2 = (17 > yo1 + b1y + 2 ? 17 : yo1 + b1y + 2) - t2y;
            if (yo2 + b2y >= 32) yo2 = yo1 + b1y + 1 - t2y;              /* tight: the lines touch */
            if (yo2 + b2y >= 32) goto done;                              /* (ValueError: does not fit) */
        }
        memset(g, 0, sizeof g);
        for (rr = 0; rr < (r2 ? 2 : 1); rr++) {
            const Map *r = rr ? r2 : r1;
            int yo = rr ? yo2 : yo1,
                xo = py_floordiv(W - (rr ? w2 : w1), 2);
            MFOR(r, x, y) {
                int gy = y + yo,
                    gx = x + xo;
                /* (IndexError) */
                if (gy >= 32 || gx >= W) {
                    g_err = 1;
                    goto done;
                }
                if (gy < 0) gy += 32;                                      /* (Python's negative index) */
                if (gx < 0) gx += W;
                if (gy < 0 || gx < 0) {
                    g_err = 1;
                    goto done;
                }
                g[gy][gx] = (u8)mget(r, x, y);
            }
        }
    }
    words = (u16 *)malloc(sizeof(u16) * (W / 4) * 32);
    if (!words) goto done;
    for (y = 0; y < 32; y++) for (x = 0; x < W / 4; x++)
        words[y * (W / 4) + x] = (u16)(g[y][x * 4] | g[y][x * 4 + 1] << 4 | g[y][x * 4 + 2] << 8
                                       | g[y][x * 4 + 3] << 12);
    out_rect(o, 256 + 92 / 4, 256 + 223, W / 4, 32, words, &k);
    ok = 1;
done:
    free(words);
    map_free(&r1);
    map_free(&r2);
    for (i = 0; i < 12; i++) {
        if (own1[i]) map_free(&l1[i]);
        if (own2[i]) map_free(&l2[i]);
    }
    for (i = 0; i < 8; i++) map_free(&L[i]);
    for (i = 0; i < n1; i++) map_free(&t1[i]);
    for (i = 0; i < n2; i++) map_free(&t2[i]);
    return ok;
}

/* ================================================================== build */
/* `GAM\0`, u32 size, then 16-bit flag words (bit 0 first; 1 = copy: back offset byte, length byte), as
   area000.gam_unpack */
static u8 *gam_unpack(const u8 *d, size_t n, size_t *out_n) {
    size_t size, len = 0, p = 8, cap;
    u8 *out;
    unsigned flags = 0;
    int left = 0;
    if (n < 8 || memcmp(d, "GAM", 4)) return 0;
    size = d[4] | d[5] << 8 | d[6] << 16 | (size_t)d[7] << 24;
    cap = size + 600;
    if (size > 0x1000000 || !(out = (u8 *)malloc(cap))) return 0;
    while (len < size) {
        int bit;
        if (left == 0) {
            if (p + 1 >= n) goto bad;
            flags = d[p] | d[p + 1] << 8;
            p += 2;
            left = 16;
        }
        bit = flags & 1;
        flags >>= 1;
        left--;
        if (bit) {
            unsigned off, ln, i;
            if (p + 1 >= n) goto bad;
            off = d[p];
            ln = d[p + 1];
            p += 2;
            for (i = 0; i < ln; i++) {
                if (len >= cap || (off ? off > len : len == 0)) goto bad;
                out[len] = out[off ? len - off : 0];
                len++;
            }
        } else {
            if (p >= n || len >= cap) goto bad;
            out[len++] = d[p++];
        }
    }
    *out_n = size;
    return out;
bad:
    free(out);
    return 0;
}

typedef u8 *(*gfx_es_reader)(const char *name, unsigned *size);
typedef void (*gfx_es_logger)(const char *msg);
/* the TBTK image (tools/gfx_es build()): malloc'd, *count rects; 0 when no part built */
u8 *gfx_es_build(gfx_es_reader read, gfx_es_logger log, size_t *len, int *count, int lang) {
    Out o;
    static const char *const labels[3] = {"TRY AGAIN", "LOAD / SAVE", "NOW LOADING"};
    int part;
    char msg[160];
    memset(&o, 0, sizeof o);
    out_put(&o, "TBTK\0\0\0\0", 8);
    for (part = 0; part < 3; part++) {
        unsigned sz = 0;
        u8 *d = 0, *page = 0;
        size_t pn = 0;
        size_t mark = o.n;
        int cnt = o.count,
            got = 0;
        g_err = 0;
        if (part == 0) {
            if ((d = read("SYSTEM/A10003", &sz))) {
                page = d;
                pn = sz;
            } else if ((d = read("SYSTEM/A10003.GAM", &sz))) {
                page = gam_unpack(d, sz, &pn);
                free(d);
                d = page;
            } else if ((d = read("SYSTEM/A10003.000", &sz))) {
                page = d;
                pn = sz;
            }
        } else if ((d = read(part == 1 ? "SYSTEM/A00400.000" : "SYSTEM/A00900.000", &sz))) {
            page = d;
            pn = sz;
        }
        if (page)
            got = part == 0 ? part_tryagain(&o, page, pn, lang)
                  : part == 1 ? part_cargar_guardar(&o, page, pn, lang)
                  : lang != 5 ? part_cargando_loc(&o, page, pn, lang)
                              : (CARGANDO_VERSION == 1 ? part_cargando_v1 : part_cargando)(&o, page, pn);
        free(d);
        if (!got || g_err) {
            o.n = mark;
            o.count = cnt;
            if (log) {
                snprintf(msg, sizeof msg, "gfx_es: %s skipped (%s)", labels[part],
                         page ? "unexpected data" : "source file missing");
                log(msg);
            }
        }
    }
    g_err = 0;
    if (!o.count || !o.b) {
        free(o.b);
        *len = 0;
        *count = 0;
        return 0;
    }
    o.b[4] = (u8)o.count;
    o.b[5] = (u8)(o.count >> 8);
    o.b[6] = 0;
    o.b[7] = 0;
    *len = o.n;
    *count = o.count;
    return o.b;
}

#ifdef GFX_ES_MAIN
/* standalone build for the check in the header comment: gfx_es DATA_DIR OUT.tbtx */
static const char *g_dir;
/* Reads a file from the test folder. */
static u8 *dir_read(const char *name, unsigned *size) {
    char path[2048];
    FILE *f;
    long n;
    u8 *d;
    snprintf(path, sizeof path, "%s/%s", g_dir, name);
    if (!(f = fopen(path, "rb"))) return 0;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    d = (u8 *)malloc((size_t)n + 4);
    if (!d || fread(d, 1, (size_t)n, f) != (size_t)n) {
        free(d);
        fclose(f);
        return 0;
    }
    fclose(f);
    *size = (unsigned)n;
    return d;
}
/* Writes a log line to stderr (test program). */
static void stderr_log(const char *m) { fprintf(stderr, "%s\n", m); }
/* Test program: builds the redrawn pictures from a folder of extracted files and writes them out. */
int main(int argc, char **argv) {
    size_t n;
    int count;
    u8 *b;
    FILE *f;
    if (argc != 3 && argc != 4) {
        fprintf(stderr, "usage: %s DATA_DIR OUT.tbtx [LANG (1-8, default 5)]\n", argv[0]);
        return 2;
    }
    g_dir = argv[1];
    b = gfx_es_build(dir_read, stderr_log, &n, &count, argc == 4 ? atoi(argv[3]) : 5);
    if (!b) {
        printf("0 rects\n");
        return 1;
    }
    if (!(f = fopen(argv[2], "wb")) || fwrite(b, 1, n, f) != n) {
        perror(argv[2]);
        return 1;
    }
    fclose(f);
    printf("%d rects\n", count);
    return 0;
}
#else
/* ------------------------------------------------------------------ in the port */
extern unsigned char *port_cd_read_named(const char *path, unsigned *size);
extern void port_printf(const char *fmt, ...);
extern int port_tex_patch_add_mem(const char *name, unsigned char *buf, unsigned n);
/* Writes a log line to the port's log. */
static void port_log(const char *m) { port_printf("[gfx_es] %s\n", m); }
/* a .GAM file unpacked (malloc'd, *out_n bytes; 0 when it is not one): shims/gfx_recipe.c reads its sources with it */
unsigned char *port_gam_unpack(const unsigned char *d, unsigned n, unsigned *out_n) {
    size_t m = 0;
    u8 *u = gam_unpack(d, n, &m);
    *out_n = (unsigned)m;
    return u;
}
/* --lang 1..8: build that language's redraws from the disc data now and hand them to the --patch-tex loader;
   1 when they were loaded */
int port_gfx_es_load(int lang) {
    size_t n;
    int count;
    u8 *b = gfx_es_build(port_cd_read_named, port_log, &n, &count, lang);
    if (!b) {
        port_printf("[gfx_es] no redraws built: the original English sprites stay\n");
        return 0;
    }
    if (port_tex_patch_add_mem("gfx_es (built from the disc data)", b, (unsigned)n) < 0) {
        free(b);
        return 0;
    }
    return 1;
}
#endif
