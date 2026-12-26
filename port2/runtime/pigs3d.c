/* --pigs3d DISC (port only, off by default): Tombi! 2's 3D pig in the place of the generic pigs' sprites, in the colours
   the first game gives them.

   DISC is the player's own Tombi! 2 disc, read as for --tomba3d (runtime/tomba3d.c); BIN/A00.BIN is needed too.  The model
   is the pig that walks its first area (2tombi2decomp, "TownCreature" in src/a00/a00.c), set A00 of CD/TOMBA2.IDX:
     - group 22, the model: 23 parts, 18 of them on the figure; 1 / 20 / 21 are its heads (eyes open, in pain, shut),
       9 / 18 / 19 its right hands, 15 / 22 the fork;
     - group 23, the poses: 407, packed as Tomba's;
     - BIN/A00.BIN: the part tree (parent, x, y, z).

   The game goes on as ever.  A pig is known by its sprite bank (a sum over four frames' rectangles, families below) and
   its frame: the banks hold other characters too, and the frames listed in pigs3d_map.inc are the pig's alone.  Those say
   which poses to play and how; frames not listed (dust, others) stay sprites.

   Its shape and paint are brought to the sprite's (build): the head larger and round, the body shorter and round, white eyes
   with small pupils, the vest plain and open over the belly, no buttons, a small fork with a round U.  The colours are entries of
   the sprite's own palette, read from VRAM when it is drawn; the light is the sprites', from above, darker at the rim. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port_runtime.h"
#include "tomba3d.h"

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;

extern char *CURRENT_OT;
extern void *NEXT_PRIM;

const char *port_pigs3d_path;

static u32 rd32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }
static int rd16(const u8 *p) { return (int16_t)(p[0] | p[1] << 8); }

/* (the port links no libm: a name it lacks becomes a stub) */
static float absolute(float a) { return a < 0 ? -a : a; }
static float root(float a)
{
    union { float f; u32 i; } u = { a };
    if (a <= 0) return 0;
    u.i = (u.i >> 1) + 0x1FBD1DF5;
    for (int k = 0; k < 3; k++) u.f = (u.f + a / u.f) / 2;
    return u.f;
}
/* degrees, 0..180, of (x, y), y >= 0 */
static float degrees(float y, float x)
{
    float w = absolute(x), t = w > y ? y / w : w > 0 || y > 0 ? w / y : 0, a = t * (57.2958f - (t - 1) * (14.02f + 3.8f * t)) - t * 12.2958f;
    if (w <= y) a = 90 - a;
    return x < 0 ? 180 - a : a;
}

/* ------------------------------------------------------------------ the model */
#define PARTS 18
#define MODELS 23
#define POSES 407
#define ROW_WING 128                               /* the texture, 256 texels wide: the heads, the vest, the wings, the palette */
#define ROW_CLUT (PORT_PIG_H - 1)
typedef struct { short v[4][3]; u8 uv[4][2]; u16 id; u8 n; } Face;
typedef struct { Face *f; int n; } Mesh;
typedef struct { float v[3][3], n[3][3]; u8 uv[3][2]; } Tri;
typedef struct { Tri *t; int n; } Shape;
typedef struct { float root[3], rot[PARTS][4], scale[PARTS][3]; } Pose;   /* rot: quaternions (w, x, y, z) */
static Mesh mesh[MODELS];
static Shape shape[MODELS];
static short tree[PARTS][4];
static Pose *poses;
static u16 tex[PORT_PIG_H][PORT_T3D_W];
static int state;                                  /* 0 not tried, 1 ready, -1 no */
static float ground;                               /* the feet under the model's origin */

static int load_meshes(const u8 *m, u32 size)
{
    if (size < 4 + 4 * MODELS || rd32(m) >> 16 != MODELS) return 0;
    for (int i = 0; i < MODELS; i++) {
        u32 o = rd32(m + 4 + 4 * i);
        if (o + 16 > size) return 0;
        int nt = (u16)rd16(m + o), nq = (u16)rd16(m + o + 2);
        const u8 *p = m + o + 16;
        if (nt + nq > 400 || p + nt * 36 + nq * 44 > m + size) return 0;
        Face *f = mesh[i].f = calloc((size_t)(nt + nq) + 1, sizeof *f);
        mesh[i].n = nt + nq;
        for (int k = 0; k < nt + nq; k++, f++) {
            int q = k >= nt;
            static const u8 at3[3][3] = { { 16, 18, 20 }, { 24, 26, 22 }, { 28, 30, 32 } };
            static const u8 at4[4][3] = { { 20, 22, 24 }, { 28, 30, 26 }, { 32, 34, 36 }, { 40, 42, 38 } };
            const u8 *t[4] = { p + 8, p + 12, q ? p + 16 : p + 34, p + 18 };
            f->id = (u16)rd16(p + 10);
            f->n = q ? 4 : 3;
            for (int j = 0; j < f->n; j++) {
                for (int a = 0; a < 3; a++) f->v[j][a] = (short)rd16(p + (q ? at4[j][a] : at3[j][a]));
                memcpy(f->uv[j], t[j], 2);
            }
            p += q ? 44 : 36;
        }
    }
    return 1;
}

/* ------------------------------------------------------------------ its new shape and paint */
/* entries of the texture's palette */
enum { CLEAR, SUIT, VEST, GLOVE, SKIN, SNOUT, METAL, HANDLE, WING, WING_DARK, WING_LIGHT, WHITE, BLACK, LINE, SEAM, NOSTRIL };
#define WING_ID 0x6DA3
#define SNOUT_ID 0x7C1F
static const float SKULL[2][3] = { { 1, -48, 0 }, { 57, 53, 56 } }, TRUNK[2][3] = { { 5, -8, 0 }, { 70, 67, 71 } };
#define HEAD_SIZE 1.2f
#define TRUNK_TALL 0.84f

static void texel(int u, int v, int c)
{
    u16 *w = &tex[v][u >> 2];
    *w = (u16)((*w & ~(15 << (u & 3) * 4)) | c << (u & 3) * 4);
}

/* a: degrees from the front, either side; h: -1 the top, 1 the bottom */
static int paint_head(float a, float h, int face)
{
    float ex = (a - 27) / 22, ey = (h + 0.10f) / 0.38f, brow = -0.22f - 0.0058f * a;
    if (face == 0) {
        float px = (a - 15) / 4.0f, py = (h - 0.0f) / 0.085f;
        if (ex * ex + ey * ey < 1 && h > brow) return px * px + py * py < 1 ? BLACK : WHITE;
        if (ex * ex * 0.8f + ey * ey * 0.85f < 1 && h > brow - 0.05f && h <= brow) return LINE;
    } else if (face == 1) {                        /* > < */
        float d = a - 12, y = h + 0.1f;
        if (d > 0 && d < 28 && absolute(absolute(y) - d * 0.0085f) < 0.045f) return LINE;
    } else if (ex * ex < 1 && absolute(h - 0.02f - 0.1f * (1 - ex * ex)) < 0.04f) return LINE;
    /* the pink hood: a point between the brows, an arch over each eye, back to the cheeks */
    float edge = a < 28 ? -0.30f - 0.0125f * a : -0.65f + (a - 28) * (a - 28) * 0.00045f;
    return h > edge && a < 74 ? SKIN : SUIT;
}

static int paint_trunk(float a, float h)
{
    float open = 34 + 10 * (h + 1), low = 0.14f - 0.0045f * absolute(a - 60);
    if (a < open || h > low) return SUIT;
    return a < open + 3 || h > low - 0.05f ? SEAM : VEST;
}

/* on the ellipsoid: degrees from the front and the height */
static void place(const float *v, const float (*e)[3], float *a, float *h)
{
    float x = (v[0] - e[0][0]) / e[1][0], y = (v[1] - e[0][1]) / e[1][1], z = (v[2] - e[0][2]) / e[1][2], l = root(x * x + y * y + z * z);
    *a = degrees(absolute(z), x);
    *h = l > 0 ? y / l : 0;
}

static void paint(const u16 *wing)
{
    for (int k = 0; k < 4; k++)
        for (int v = 0; v < 64; v++)
            for (int u = 0; u < 128; u++) {
                float a = ((float)u + 0.5f) * 180 / 128, h = ((float)v + 0.5f) / 32 - 1;
                texel(u + (k & 1) * 128, v + (k >> 1) * 64, k == 3 ? paint_trunk(a, h) : paint_head(a, h, k));
            }
    for (int v = 0; v < 31; v++)
        for (int u = 0; u < 63; u++) {
            int c = wing[v * 64 + u], l = (c & 31) + (c >> 5 & 31) + (c >> 10 & 31);
            texel(u, ROW_WING + v, !c ? CLEAR : l < 36 ? WING_DARK : l < 52 ? WING : WING_LIGHT);
        }
    for (int v = 0; v < 24; v++)                   /* the snout from the front: two nostrils */
        for (int u = 0; u < 32; u++) {
            float x = (absolute((float)u - 15.5f) - 5.5f) / 2.6f, y = ((float)v - 11) / 5.5f;
            texel(192 + u, ROW_WING + v, x * x + y * y < 1 ? NOSTRIL : SNOUT);
        }
    for (int c = 0; c < 16; c++) for (int k = 0; k < 64; k++) texel(64 + c * 8 + k % 8, ROW_WING + k / 8, c);
}
static void flat(u8 *uv, int c)
{
    uv[0] = (u8)(64 + c * 8 + 4);
    uv[1] = ROW_WING + 4;
}

static void unit(float *n)
{
    float l = root(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
    for (int k = 0; k < 3 && l > 0; k++) n[k] /= l;
}

/* the normals: smooth over the triangles from..to */
static void normals(Tri *t, int n)
{
    for (int i = 0; i < n; i++)
        for (int j = 0; j < 3; j++) {
            float s[3] = { 0, 0, 0 };
            for (int k = 0; k < n; k++)
                for (int c = 0; c < 3; c++) {
                    const float *a = t[k].v[c], *b = t[i].v[j];
                    if (absolute(a[0] - b[0]) + absolute(a[1] - b[1]) + absolute(a[2] - b[2]) > 0.5f) continue;
                    const float *p = t[k].v[0], *q = t[k].v[1], *r = t[k].v[2];
                    float u[3] = { q[0] - p[0], q[1] - p[1], q[2] - p[2] }, w[3] = { r[0] - p[0], r[1] - p[1], r[2] - p[2] };
                    s[0] += u[1] * w[2] - u[2] * w[1];
                    s[1] += u[2] * w[0] - u[0] * w[2];
                    s[2] += u[0] * w[1] - u[1] * w[0];
                    break;
                }
            for (int k = 0; k < 3; k++) s[k] = -s[k];          /* (the corners go round the other way) */
            unit(s);
            memcpy(t[i].n[j], s, sizeof s);
        }
}

/* each triangle in four, its new corners out on the curve its normals give (Phong tessellation) */
static int quarter(Tri *o, const Tri *t, int n, float curve)
{
    for (int i = 0; i < n; i++, t++) {
        float m[3][3];
        for (int j = 0; j < 3; j++) {
            const float *a = t->v[j], *b = t->v[(j + 1) % 3], *p = t->n[j], *q = t->n[(j + 1) % 3];
            float da = 0, db = 0;
            for (int k = 0; k < 3; k++) {
                m[j][k] = (a[k] + b[k]) / 2;
                da += (m[j][k] - a[k]) * p[k];
                db += (m[j][k] - b[k]) * q[k];
            }
            for (int k = 0; k < 3; k++) m[j][k] -= curve * (da * p[k] + db * q[k]) / 2;
        }
        const float *c[4][3] = { { t->v[0], m[0], m[2] }, { m[0], t->v[1], m[1] }, { m[2], m[1], t->v[2] }, { m[0], m[1], m[2] } };
        for (int q = 0; q < 4; q++, o++) for (int j = 0; j < 3; j++) memcpy(o->v[j], c[q][j], 12);
    }
    return n * 4;
}

static void tri(Tri *t, const float *a, const float *b, const float *c, int colour)
{
    memcpy(t->v[0], a, 12);
    memcpy(t->v[1], b, 12);
    memcpy(t->v[2], c, 12);
    for (int j = 0; j < 3; j++) flat(t->uv[j], colour);
}

/* a tube of five sides along the points; closed: with a flat end */
static int tube(Tri *t, const float (*p)[2], int n, float r, int colour)
{
    int count = 0;
    float ring[16][5][3];
    for (int i = 0; i < n; i++) {
        float d[2] = { p[i + 1 < n ? i + 1 : i][0] - p[i ? i - 1 : 0][0], p[i + 1 < n ? i + 1 : i][1] - p[i ? i - 1 : 0][1] },
              l = root(d[0] * d[0] + d[1] * d[1]);
        for (int k = 0; k < 5; k++) {
            float c = port_t3d_sine((float)k * 819.2f + 1024) * r, s = port_t3d_sine((float)k * 819.2f) * r;
            ring[i][k][0] = p[i][0] - d[1] / l * c;
            ring[i][k][1] = p[i][1] + d[0] / l * c;
            ring[i][k][2] = s;
        }
    }
    for (int i = 0; i + 1 < n; i++)
        for (int k = 0; k < 5; k++) {
            int m = (k + 1) % 5;
            tri(&t[count++], ring[i][k], ring[i][m], ring[i + 1][k], colour);
            tri(&t[count++], ring[i][m], ring[i + 1][m], ring[i + 1][k], colour);
        }
    for (int e = 0; e < 2; e++)
        for (int k = 1; k < 4; k++) {
            float (*q)[3] = ring[e ? n - 1 : 0];
            tri(&t[count++], q[0], q[e ? k : k + 1], q[e ? k + 1 : k], colour);
        }
    return count;
}

/* the fork: a thin handle and a round U; the winged pigs' has a third point */
static void build_fork(Shape *s, int three)
{
    static const float SHAFT[2][2] = { { 0, 100 }, { 0, -86 } }, MIDDLE[2][2] = { { 0, -88 }, { 0, -178 } };
    float u[13][2];
    int n;
    s->t = calloc(200, sizeof(Tri));
    n = tube(s->t, SHAFT, 2, 7, HANDLE);
    normals(s->t, n);
    for (int i = 0; i < 9; i++) {
        float a = (float)i * 256;
        u[i + 2][0] = port_t3d_sine(a + 1024) * 33;
        u[i + 2][1] = -124 + port_t3d_sine(a) * 33;
    }
    u[0][0] = u[1][0] = 33;
    u[11][0] = u[12][0] = -33;
    u[0][1] = u[12][1] = -178;
    u[1][1] = u[11][1] = -150;
    s->n = n + tube(s->t + n, u, 13, 6.5f, METAL);
    normals(s->t + n, s->n - n);
    if (!three) return;
    n = s->n;
    s->n += tube(s->t + n, MIDDLE, 2, 6.5f, METAL);
    normals(s->t + n, s->n - n);
}

static void build(void)
{
    for (int i = 0; i < MODELS; i++) {
        int head = i == 1 || i == 20 || i == 21, ear = i == 2 || i == 3, wing = i == 16 || i == 17;
        const float (*round)[3] = head ? SKULL : i == 0 ? TRUNK : 0;
        if (i == 15 || i == 22) {
            build_fork(&shape[i], i == 22);
            continue;
        }
        Tri *t = calloc((size_t)mesh[i].n * 8 + 1, sizeof *t), *o = calloc((size_t)mesh[i].n * 8 + 1, sizeof *o);
        int total = 0;
        for (int part = 0; part < (head ? 2 : 1); part++) {    /* a head: the skull, then the snout */
            int n = 0;
            for (int f = 0; f < mesh[i].n; f++) {
                static const u8 half[2][3] = { { 0, 1, 2 }, { 1, 3, 2 } };
                const Face *c = &mesh[i].f[f];
                if (head && (c->id == SNOUT_ID) != part) continue;
                for (int h = 0; h < c->n - 2; h++, n++)
                    for (int j = 0; j < 3; j++) {
                        for (int k = 0; k < 3; k++) t[n].v[j][k] = c->v[half[h][j]][k];
                        t[n].uv[j][0] = c->uv[half[h][j]][0];
                        t[n].uv[j][1] = (u8)(c->uv[half[h][j]][1] - 200 + ROW_WING);
                    }
            }
            Tri *d = o + total;
            if (wing) memcpy(d, t, (size_t)n * sizeof *t);
            else {
                normals(t, n);
                if (!ear) n = quarter(d, t, n, part ? 0.35f : 0.75f);
                else memcpy(d, t, (size_t)n * sizeof *t);
            }
            for (int k = 0; k < n; k++)
                for (int j = 0; j < 3; j++) {
                    float *v = d[k].v[j], a, h;
                    if (round && !part) {
                        float l = 0;
                        for (int c = 0; c < 3; c++) l += (v[c] - round[0][c]) * (v[c] - round[0][c]) / (round[1][c] * round[1][c]);
l = 1 + (1 / root(l) - 1) * (head ? 0.85f : 0.7f);
                        for (int c = 0; c < 3; c++) v[c] = round[0][c] + (v[c] - round[0][c]) * l;
                        place(v, round, &a, &h);
                        a = a * 128 / 180;
                        h = (h + 1) * 32;
                        d[k].uv[j][0] = (u8)((a > 127 ? 127 : a) + (i == 20 ? 128 : i == 0 ? 128 : 0));
                        d[k].uv[j][1] = (u8)((h > 63 ? 63 : h) + (i == 21 || i == 0 ? 64 : 0));
                    } else if (!wing) flat(d[k].uv[j], ear ? SKIN : head ? SNOUT : i == 6 || i == 9 || i == 12 || i == 14 || i == 18 || i == 19 ? GLOVE : SUIT);
                    if (part) {                                /* the snout: flatter */
                        float u = 16 + v[2] * 0.5f, w = 11.5f + (v[1] + 17) * 0.55f;
                        d[k].uv[j][0] = (u8)(192 + (u < 0 ? 0 : u > 31 ? 31 : u));
                        d[k].uv[j][1] = (u8)(ROW_WING + (w < 0 ? 0 : w > 23 ? 23 : w));
                        v[0] = 44 + (v[0] - 48) * 0.8f;
                        v[1] = -17 + (v[1] + 17) * 0.85f;
                        v[2] *= 0.85f;
                    }
                    if (head) for (int c = 0; c < 3; c++) v[c] *= HEAD_SIZE;
                    if (i == 0) v[1] *= TRUNK_TALL;
                }
            normals(d, n);
            total += n;
        }
        shape[i].t = o;
        shape[i].n = total;
        free(t);
    }
    for (int i = 1; i < 3; i++) for (int a = 1; a < 4; a++) tree[i + 1][a] = (short)((float)tree[i + 1][a] * HEAD_SIZE);
    for (int i = 1; i < PARTS; i++) if (!tree[i][0]) tree[i][2] = (short)((float)tree[i][2] * TRUNK_TALL);
}

/* the disc's angles (X * Y * Z, 4096 = a turn) as a quaternion, and that as a matrix */
static void turned(float *o, const float *r)
{
    float a = port_t3d_sine(r[0] / 2), A = port_t3d_sine(r[0] / 2 + 1024), b = port_t3d_sine(r[1] / 2), B = port_t3d_sine(r[1] / 2 + 1024),
          c = port_t3d_sine(r[2] / 2), C = port_t3d_sine(r[2] / 2 + 1024);
    o[0] = A * B * C - a * b * c;
    o[1] = a * B * C + A * b * c;
    o[2] = A * b * C - a * B * c;
    o[3] = A * B * c + a * b * C;
}

static void matrix(float (*o)[3], const float *q)
{
    float w = q[0], x = q[1], y = q[2], z = q[3];
    o[0][0] = 1 - 2 * (y * y + z * z), o[0][1] = 2 * (x * y - w * z), o[0][2] = 2 * (x * z + w * y);
    o[1][0] = 2 * (x * y + w * z), o[1][1] = 1 - 2 * (x * x + z * z), o[1][2] = 2 * (y * z - w * x);
    o[2][0] = 2 * (x * z - w * y), o[2][1] = 2 * (y * z + w * x), o[2][2] = 1 - 2 * (x * x + y * y);
}

static int load_poses(const u8 *b, u32 size)
{
    poses = calloc(POSES, sizeof *poses);
    for (int k = 0; k < POSES; k++) {
        if (4 * (u32)k + 4 > size) return 0;
        u32 w = rd32(b + 4 * k), o = w & 0xFFFFFF, fl = w >> 24, nib = 0;
        int n = fl & 0x3F;
        Pose *p = &poses[k];
        if (n < PARTS || n > PARTS + 1 || o + (u32)(fl & 0x40 ? n * 9 + 9 : (n * 9 + 10) / 2) > size) return 0;
#define NIB(i) (b[o + (i) / 2] >> ((i) & 1 ? 0 : 4) & 15)
#define TWELVE() (nib += 3, NIB(nib - 3) << 8 | NIB(nib - 2) << 4 | NIB(nib - 1))
        if (fl & 0x80) {
            for (int a = 0; a < 3; a++) {
                int v = TWELVE();
                p->root[a] = (float)(v & 0x800 ? v - 4096 : v);
            }
            if (fl & 0x40) nib = 18;
        }
        for (int i = 0; i < PARTS; i++) {
            float t[3];
            for (int a = 0; a < 3; a++) t[a] = (float)TWELVE();
            turned(p->rot[i], t);
            for (int a = 0; a < 3; a++) p->scale[i][a] = fl & 0x40 ? (float)TWELVE() / 512.0f : 1.0f;
        }
    }
    return 1;
}

static int load_tree(const u8 *x, u32 size)
{
    static const short FIRST[8] = { -1, 0, 0, 0, 0, -4, -69, 0 };
    for (u32 o = 0; o + 8 * PARTS <= size; o += 4) {
        int k = 0;
        while (k < 8 && rd16(x + o + 2 * (u32)k) == FIRST[k]) k++;
        if (k < 8) continue;
        for (int i = 0; i < PARTS; i++) {
            for (int a = 0; a < 4; a++) tree[i][a] = (short)rd16(x + o + 8 * i + 2 * a);
            if (tree[i][0] >= i) k = 0;
        }
        if (k) return 1;
    }
    return 0;
}

static void load_texture(u16 (*v)[1024])
{
    u16 wing[31 * 64];
    for (int j = 0; j < 31; j++)
        for (int i = 0; i < 64; i++) wing[j * 64 + i] = v[WING_ID >> 6][(WING_ID & 63) * 16 + (v[256 + 200 + j][512 + i / 4] >> i % 4 * 4 & 15)];
    paint(wing);
}

/* lean: the second game's pig never flies; leaning forward it does, with the head up, the fork level and the wings large */
static void figure(const Pose *p, float yaw, float lean, float (*rot)[3][3], float (*pos)[3])
{
    float base[3][3], turn[3] = { 0, yaw, lean }, back[2][3][3];
    port_t3d_euler(base, turn);
    for (int h = 0; h < 2; h++) {                              /* the turn that takes part of the lean off again: head, fork */
        float e[3][3], less[3] = { 0, yaw, lean * (h ? -0.1f : 0.35f) };
        port_t3d_euler(e, less);
        for (int a = 0; a < 3; a++)
            for (int k = 0; k < 3; k++) back[h][a][k] = e[a][0] * base[k][0] + e[a][1] * base[k][1] + e[a][2] * base[k][2];
    }
    for (int i = 0; i < PARTS; i++) {
        int up = tree[i][0];
        float r[3][3];
        matrix(r, p->rot[i]);
        for (int a = 0; a < 3; a++) for (int k = 0; k < 3; k++) r[a][k] *= p->scale[i][k];
        port_t3d_mul(rot[i], up < 0 ? base : rot[up], r);
        if (lean > 0 && (i == 1 || i == 15)) {
            memcpy(r, rot[i], sizeof r);
            port_t3d_mul(rot[i], back[i == 15], r);
        }
        if (i >= 16) for (int a = 0; a < 3; a++) for (int k = 0; k < 3; k++) rot[i][a][k] *= 1.35f + (lean > 0 ? lean / 1500 : 0);
        for (int a = 0; a < 3; a++) {
            const float *q = up < 0 ? base[a] : rot[up][a];
            float r0 = up < 0 ? q[0] * p->root[0] + q[1] * p->root[1] + q[2] * p->root[2] : pos[up][a];
            pos[i][a] = q[0] * tree[i][1] + q[1] * tree[i][2] + q[2] * tree[i][3] + r0;
        }
    }
}

static int load(void)
{
    u32 xs = 0, is = 0, ds = 0, gs = 0, ok = 0;
    u8 *x = port_t3d_file(port_pigs3d_path, "BIN", "A00.BIN", &xs), *ix = port_t3d_file(port_pigs3d_path, "CD", "TOMBA2.IDX", &is),
       *d = port_t3d_file(port_pigs3d_path, "CD", "TOMBA2.DAT", &ds), *g = port_t3d_file(port_pigs3d_path, "CD", "TOMBA2.IMG", &gs);
    u16 (*v)[1024] = calloc(512, sizeof *v);
    if (x && ix && d && g && v && is >= 5 * 2048) {
        /* set A00 = the fifth sector; the resident set (the second) has pages of its own under it */
        const u8 *r = ix + 2048, *w = ix + 4 * 2048;
        u32 dat = rd32(w + 8), end = rd32(w + 12), n = rd32(w + 16), at[2] = { 0, 0 }, to[2] = { end, end };
        for (int k = 0; k < 2; k++)
            for (u32 i = 0; i < n && i < 500; i++) if (rd32(w + 20 + 4 * i) >> 24 == 22 + (u32)k) at[k] = dat + (rd32(w + 20 + 4 * i) & 0xFFFFFF);
        for (int k = 0; k < 2; k++)
            for (u32 i = 0; i < n && i < 500; i++) {
                u32 e = dat + (rd32(w + 20 + 4 * i) & 0xFFFFFF);
                if (e > at[k] && e < to[k]) to[k] = e;
            }
        ok = at[0] && at[1] && end <= ds && rd32(r) < rd32(r + 4) && rd32(r + 4) <= gs && rd32(w) < rd32(w + 4) && rd32(w + 4) <= gs
             && load_tree(x, xs) && load_meshes(d + at[0], to[0] - at[0]) && load_poses(d + at[1], to[1] - at[1])
             && port_t3d_images(g + rd32(r), rd32(r + 4) - rd32(r), v) && port_t3d_images(g + rd32(w), rd32(w + 4) - rd32(w), v);
    }
    if (ok) {                                      /* the ground: the lowest corner of the figure standing */
        load_texture(v);
        build();
        float rot[PARTS][3][3], pos[PARTS][3];
        figure(&poses[8], 0, 0, rot, pos);
        ground = 0;
        for (int i = 0; i < 15; i++)
            for (int f = 0; f < shape[i].n; f++)
                for (int j = 0; j < 3; j++) {
                    const float *c = shape[i].t[f].v[j];
                    float y = rot[i][1][0] * c[0] + rot[i][1][1] * c[1] + rot[i][1][2] * c[2] + pos[i][1];
                    if (y > ground) ground = y;
                }
    }
    free(x);
    free(ix);
    free(d);
    free(g);
    free(v);
    port_printf(ok ? "[port2] pigs3d: Tombi! 2's pig read from %s\n"
                   : "[port2] pigs3d: %s is not a Tombi! 2 disc this can read; the sprites stay\n", port_pigs3d_path);
    return ok ? 1 : -1;
}

/* ------------------------------------------------------------------ the colours */
/* the entry of the sprite's palette for each entry of the texture's, and how bright against it, in 1/16 */
static const u8 PINK[16][2] = { { 0, 0 }, { 9, 16 }, { 15, 16 }, { 11, 16 }, { 1, 16 }, { 8, 17 }, { 11, 14 }, { 3, 14 },
                                { 8, 16 }, { 7, 16 }, { 9, 16 }, { 11, 16 }, { 5, 12 }, { 4, 13 }, { 15, 13 }, { 14, 11 } },
                PURPLE[16][2] = { { 0, 0 }, { 7, 17 }, { 7, 17 }, { 12, 16 }, { 3, 16 }, { 8, 17 }, { 2, 14 }, { 5, 16 },
                                  { 14, 17 }, { 14, 12 }, { 14, 21 }, { 2, 16 }, { 1, 16 }, { 6, 12 }, { 7, 17 }, { 11, 12 } };

#define LISTS 64
static PortT3dTri *pool;                           /* LISTS x PORT_PIG_TRIS */
static struct { int n; u8 purple, spun; u16 clut; } list[LISTS];
static int turn;

/* spun: turned over since the picture before (--fps: a straight line between the two would fold it up) */
int port_pigs3d_spun(unsigned i) { return i < LISTS && list[i].spun; }
const PortT3dTri *port_pigs3d_list(unsigned i, int *n, unsigned *clut)
{
    if (i >= LISTS || !pool) return 0;
    *n = list[i].n;
    *clut = list[i].clut;
    return pool + i * PORT_PIG_TRIS;
}
const unsigned short *port_pigs3d_texture(unsigned i, const unsigned short *clut)
{
    const u8 (*how)[2] = list[i].purple ? PURPLE : PINK;
    for (int k = 1; k < 16; k++) {
        int out = 0;
        for (int a = 0; a < 3; a++) {
            int p = (clut[how[k][0]] >> 5 * a & 31) * how[k][1] / 16;
            out |= (p > 31 ? 31 : p) << 5 * a;
        }
        tex[ROW_CLUT][k] = (u16)(out ? out : 0x0421);
    }
    return &tex[0][0];
}

/* ------------------------------------------------------------------ which poses for which frame */
enum { KOMA = 1, MOUNT, TOWN, WINGS };             /* families of sprite banks */
enum { LOOP, ONCE, FREE };
enum { EYES, PAIN, SHUT };
enum { NONE, FORK };
#define UP 360
#define PRONE 239
enum { FEET, LOW, TOP, MID };                      /* what is lined up with the sprite: the ground, its lowest point, its top
                                                      (Tomba is on it), its middle */
typedef struct { u8 family, f0, f1, mode; short k0, k1; u8 rate; short yaw; u8 face, held, place; short lean, fork; } Map;
static const Map MAP[] = {
#include "pigs3d_map.inc"
};
#define MAPS (int)(sizeof MAP / sizeof MAP[0])

/* the family of a sprite bank: a sum over the rectangles (w, h, dx, dy) of frames 3, 6, 7 and 8 */
static int family(const u8 *bank)
{
    static const struct { u32 sum; int family; } KNOWN[] = {
        { 0x353246F1, KOMA }, { 0x6F525ADE, MOUNT }, { 0xBF8A923E, TOWN }, { 0xF02E2C28, WINGS },
    };
    static const u8 at[4] = { 3, 6, 7, 8 };
    u32 h = 0;
    if (((u16)rd16(bank + 2) >> 2) < 9) return 0;
    for (int k = 0; k < 4; k++) {
        int n = rd16(bank + 4 * at[k]);
        const u8 *q = bank + (u16)rd16(bank + 4 * at[k] + 2);
        for (int i = 0; i < n && i < 30; i++, q += 16) h = (((h * 31 + q[10]) * 31 + q[11]) * 31 + q[14]) * 31 + q[15];
    }
    for (int i = 0; i < 4; i++) if (KNOWN[i].sum == h) return KNOWN[i].family;
    return 0;
}

static void pitch(float *p, float angle)
{
    float t[3] = { 0, 0, angle }, q[4], n[4];
    turned(q, t);
    n[0] = q[0] * p[0] - q[3] * p[3];
    n[1] = q[0] * p[1] - q[3] * p[2];
    n[2] = q[0] * p[2] + q[3] * p[1];
    n[3] = q[0] * p[3] + q[3] * p[0];
    memcpy(p, n, sizeof n);
}

static void mix(Pose *o, const Pose *a, const Pose *b, float t)
{
    for (int k = 0; k < 3; k++) o->root[k] = a->root[k] + (b->root[k] - a->root[k]) * t;
    for (int i = 0; i < PARTS; i++) {
        /* (a blend of the angles swings a part round between two poses that are nearly the same) */
        const float *p = a->rot[i], *q = b->rot[i];
        float side = p[0] * q[0] + p[1] * q[1] + p[2] * q[2] + p[3] * q[3] < 0 ? -t : t, len = 0, r[4];
        for (int k = 0; k < 4; k++) {
            r[k] = p[k] * (1 - t) + q[k] * side;
            len += r[k] * r[k];
        }
        len = len > 0 ? 1 / root(len) : 1;
        for (int k = 0; k < 4; k++) o->rot[i][k] = r[k] * len;
        for (int k = 0; k < 3; k++) o->scale[i][k] = a->scale[i][k] + (b->scale[i][k] - a->scale[i][k]) * t;
    }
}

#define SCALE 0.164f            /* pixels per unit of the second game's: the sprites' size */
#define FAR_AWAY 1500.0f        /* the eye's distance, for a little perspective within the figure */
#define PIGS 32
static struct Pig {
    const void *o;
    const Map *m;
    int frame, shown;
    float tick, blend, yaw, lean, off, ang, fork, neck;
    Pose from, now;
} pigs[PIGS];

static int nearer(const void *a, const void *b)
{
    float d = ((const PortT3dTri *)b)->z - ((const PortT3dTri *)a)->z;
    return d < 0 ? -1 : d > 0;
}

/* research: PORT_PIG_SHOW=FRAME holds every pig still from FRAME on and shows the frames of its bank one
   after the other, 8 pictures each, with and without --pigs3d, to compare the sprite and the model; PORT_PIG_LIST=A,B,... only those */
static void show_all(u8 *o)
{
    static int from = -1;
    static u8 *who[8], at[8][12];
    int i = 0;
    static short step[4] = { 0, 0, 0, 0x3FFF };
    if (from < 0) from = getenv("PORT_PIG_SHOW") ? atoi(getenv("PORT_PIG_SHOW")) : 0;
    if (!from || port_frame < from) return;
    if (!family(*(const u8 *const *)(o + 0x3c))) return;
    while (i < 7 && who[i] && who[i] != o) i++;
    if (!who[i]) memcpy(at[i], (who[i] = o) + 0x10, 12);
    if (who[i] != o) return;
    step[0] = (short)((port_frame - from) / 8);
    for (const char *l = getenv("PORT_PIG_LIST"), *k = l; l; k = strchr(k, ',') + 1) {
        if (!step[0] || !strchr(k, ',')) {
            step[0] = (short)atoi(k);
            break;
        }
        step[0]--;
    }
    if (step[0] >= (u16)rd16(*(const u8 *const *)(o + 0x3c) + 2) >> 2) step[0] = 0;
    memcpy(o + 0x10, at[i], 12);
    *(const short **)(o + 0x24) = step;
    *(short *)(o + 0x2c) = 0x3000;
    *(int *)(o + 0x8c) = 0;
}

/* the sprite drawers' first step (port/fixes.txt): 1 = the model stands in for this sprite.  xy: its place on the screen,
   z: its ordering table depth, size: 4096 = 1 */
int port_pigs3d_draw(void *obj, int xy, int z, int size)
{
    const u8 *o = obj, *bank;
    const short *step;
    const Map *m = 0;
    struct Pig *s = 0;
    int fam, fr;
    show_all(obj);
    if (!port_pigs3d_path || state < 0) return 0;
    bank = *(const u8 *const *)(o + 0x3c);
    step = *(const short *const *)(o + 0x24);
    if (!bank || !(fam = family(bank))) return 0;
    fr = step[0];
    for (int i = 0; i < MAPS && !m; i++) if (MAP[i].family == fam && fr >= MAP[i].f0 && fr <= MAP[i].f1) m = &MAP[i];
    if (!m) return 0;
    const u8 *q = bank + (u16)rd16(bank + 4 * fr + 2);
    int parts = rd16(bank + 4 * fr);
    u16 clut = (u16)rd16(q + 2);
    if (fam != WINGS && clut != 0x7C13) return 0;             /* (another character in the pig's place in this area) */
    if (!state && (state = load()) < 0) return 0;
    if (!pool && !(pool = calloc(LISTS * PORT_PIG_TRIS, sizeof *pool))) return 0;

    /* this pig's own record */
    for (int i = 0; i < PIGS; i++) {
        if (pigs[i].o == obj) {
            s = &pigs[i];
            break;
        }
        if (!s || pigs[i].shown < s->shown) s = &pigs[i];
    }
    int fresh = s->o != obj || port_frame - s->shown > 10 || port_frame < s->shown;
    if (fresh) {
        memset(s, 0, sizeof *s);
        s->o = obj;
        s->blend = 1;
    }
    if (s->m != m) {
        /* (the same poses go on over a change of frames) */
        if (!s->m || s->m->k0 != m->k0 || s->m->mode != m->mode) {
            s->from = s->now;
            s->blend = fresh ? 1 : 0;
            s->tick = 0;
        }
        s->m = m;
    }

    /* the pose */
    Pose want;
    int dir = m->k1 < m->k0 ? -1 : 1, n = (m->k1 - m->k0) * dir + 1;
    float at;
    if (m->mode == FREE) {
        at = s->tick;
        s->tick += 1.0f / m->rate;
        if (s->tick >= (float)n) s->tick -= (float)n;
    } else {                                                   /* by the script: how far through its frames */
        int dur = (u16)step[3] & 0x3FFF, gone = dur - *(const short *)(o + 0x2c), d = dur > 12 ? 6 : dur;
        float ph = (float)(fr - m->f0) + (d > 0 && gone > 0 ? gone >= d ? 0.99f : (float)gone / (float)d : 0);
        ph /= (float)(m->f1 - m->f0 + 1);
        at = m->mode == LOOP ? ph * (float)(n * m->rate) : ph * (float)(n - 1);
    }
    int a = (int)at, b;
    at -= (float)a;
    if (m->mode == ONCE) b = a + 1 < n ? a + 1 : n - 1;
    else b = (a + 1) % n;
    a %= n;
    mix(&want, &poses[m->k0 + dir * a], &poses[m->k0 + dir * b], at);
    if (s->blend < 1) {
        s->blend += 0.2f;
        if (s->blend > 1) s->blend = 1;
        mix(&want, &s->from, &want, s->blend);
    }
    s->now = want;
    if (m->k0 == PRONE) {                          /* lying: the head up on its chin, the arms ahead */
        pitch(want.rot[1], -620);
        pitch(want.rot[4], -700);
        pitch(want.rot[7], -700);
    }

    /* the way it faces (the sprites look left); a turn goes past the screen side */
    float yaw = o[0x2e] & 1 ? 2048.0f - m->yaw : m->yaw;
    if (fresh) {
        s->yaw = yaw;
        s->lean = m->lean;
    }
    s->lean += (m->lean - s->lean) * 0.2f;
    while (yaw - s->yaw > 2100) s->yaw += 4096;
    while (yaw - s->yaw < -2100) s->yaw -= 4096;
    s->yaw += (yaw - s->yaw) * 0.25f;

    float rot[PARTS][3][3], pos[PARTS][3], scale = SCALE * (float)size / 4096.0f, top = 1e9f, bottom = -1e9f;
    figure(&want, s->yaw, s->lean, rot, pos);
    s->neck += ((m->k0 == PRONE ? 44.0f : 0) - s->neck) * (fresh ? 1 : 0.25f);
    for (int i = 1; i < 4; i++) for (int k = 0; k < 3; k++) pos[i][k] -= rot[0][k][1] * s->neck;
    if (m->fork) {                                 /* the fork as in the sprite: flat to the screen */
        float side = o[0x2e] & 1 ? 1.0f : -1.0f, to = m->fork == UP ? 0 : side * (float)m->fork * 4096 / 360, e[3] = { 0, 0, 0 }, up;
        int carried = m->fork > 0 && m->fork != UP;
        e[1] = side * (carried ? -330 : 160);
        if (fresh) s->fork = to;
        s->fork += (to - s->fork) * 0.25f;
        e[2] = s->fork;
        port_t3d_euler(rot[15], e);
        up = 58;
        if (m->fork == UP) pos[15][1] = ground - 100, pos[15][0] -= side * 24;
        if (!carried) pos[15][2] = -85;                    /* in front of the pig */
        else for (int k = 0; k < 3; k++) pos[15][k] -= rot[15][k][1] * up;     /* over the shoulder */
    }
    PortT3dTri *t = pool + turn * PORT_PIG_TRIS;
    int count = 0;
    for (int i = 0; i < PARTS; i++) {
        if (i >= 16 && fam != WINGS) continue;                 /* only the flying ones have wings here */
        if (i == 15 && m->held == NONE) continue;
        const Shape *g = &shape[i == 1 && m->face ? 19 + m->face : i == 9 && m->held == NONE ? 18 : i == 15 && fam == WINGS ? 22 : i];
        for (int f = 0; f < g->n && count < PORT_PIG_TRIS; f++) {
            const Tri *c = &g->t[f];
            float p[3][3];
            for (int j = 0; j < 3; j++) {
                for (int k = 0; k < 3; k++)
                    p[j][k] = rot[i][k][0] * c->v[j][0] + rot[i][k][1] * c->v[j][1] + rot[i][k][2] * c->v[j][2] + pos[i][k];
                float k = scale * FAR_AWAY / (FAR_AWAY + p[j][2]);
                p[j][0] *= k;
                p[j][1] *= k;
                if (i < 15) {
                    if (p[j][1] < top) top = p[j][1];
                    if (p[j][1] > bottom) bottom = p[j][1];
                }
            }
            if ((p[1][0] - p[0][0]) * (p[2][1] - p[0][1]) - (p[1][1] - p[0][1]) * (p[2][0] - p[0][0]) <= 0) continue;
            PortT3dTri *r = &t[count++];
            r->z = (p[0][2] + p[1][2] + p[2][2]) / 3;
            r->clut = ROW_CLUT;
            for (int j = 0; j < 3; j++) {
                float n[3];
                for (int k = 0; k < 3; k++) n[k] = rot[i][k][0] * c->n[j][0] + rot[i][k][1] * c->n[j][1] + rot[i][k][2] * c->n[j][2];
                unit(n);
                /* from above and the front; darker, and to purple, underneath and at the rim, as the sprites are drawn */
                float l = -0.25f * n[0] - 0.65f * n[1] - 0.72f * n[2], rim = 1 + n[2] / 0.55f;
                l = 0.66f + 0.6f * l;
                if (rim > 0) l -= 0.34f * (rim > 1 ? 1 : rim);
                l = l < 0.38f ? 0.38f : l > 1.2f ? 1.2f : l;
                if ((i == 2 || i == 3) && l < 0.88f) l = 0.88f;
                r->x[j] = p[j][0];
                r->y[j] = p[j][1];
                for (int k = 0; k < 3; k++) r->rgb[j][k] = (u8)(128 * (l < 1 && k == 1 ? l * (0.86f + 0.14f * l) : l));
                memcpy(r->uv[j], c->uv[j], 2);
            }
        }
    }
    qsort(t, (size_t)count, sizeof *t, nearer);

    /* up or down: with the sprite's rectangles (dx, dy at 14 / 15, size at 10 / 11) */
    int hi = 127, lo = -128, floor = 0;
    for (int i = 0; i < parts && i < 30; i++) {
        int y0 = (signed char)q[16 * i + 15], y1 = y0 + q[16 * i + 11];
        if (y0 < hi) hi = y0;
        if (y1 > lo) lo = y1;
    }
    {   /* the ground: the feet of a frame that stands (the bank's running, walking or seated pig) */
        static const u8 STANDS[5] = { 0, 10, 136, 9, 40 };
        const u8 *g = bank + (u16)rd16(bank + 4 * STANDS[fam] + 2);
        for (int i = 0; i < rd16(bank + 4 * STANDS[fam]); i++) {
            int y1 = (signed char)g[16 * i + 15] + g[16 * i + 11];
            if (y1 > floor) floor = y1;
        }
    }
    float k = (float)size / 4096.0f,
          off = m->place == MID ? (float)(hi + lo) / 2 * k - (top + bottom) / 2
              : m->place == LOW ? (float)lo * k - bottom : m->place == TOP ? (float)hi * k - top
              : (float)floor * k - ground * scale;
    s->off = fresh ? off : s->off + (off - s->off) * 0.35f;
    s->shown = port_frame;

    /* the sprite's own turn: the same formula as its corners */
    float ang = (float)(*(const int *)(o + 0x8c) & 255) * 16, sn = port_t3d_sine(ang), cs = port_t3d_sine(ang + 1024);
    int sx = (short)xy, sy = xy >> 16, by = (int)(ang - s->ang) & 4095, spun = fresh || (by > 400 && by < 4096 - 400);
    s->ang = ang;
    for (int i = 0; i < count; i++)
        for (int j = 0; j < 3; j++) {
            float x = t[i].x[j], y = t[i].y[j] + s->off;
            t[i].x[j] = (float)sx + x * cs + y * sn;
            t[i].y[j] = (float)sy - x * sn + y * cs;
        }
    if (getenv("PORT_PIG_LOG")) port_printf("PIG %d: %p family %d frame %d at %d,%d size %d turn %d\n", port_frame, obj, fam, fr, sx, sy, size, *(const int *)(o + 0x8c) & 255);

    /* the marker, where the sprite's parts go (runtime/tomba3d.c) */
    int slot = ((signed char)o[0x0f] + (o[0x0b] ? 0 : z)) << 2;
    if (slot < 0) slot = 0;
    u32 *ot = (u32 *)(CURRENT_OT + 0x10 + slot), *w = NEXT_PRIM;
    if ((unsigned)((char *)ot - CURRENT_OT) >= 0xca0) return 1;
    list[turn].n = count;
    list[turn].purple = fam == WINGS;
    list[turn].spun = (u8)spun;
    list[turn].clut = o[0x0d] & 1 ? *(const u16 *)(o + 8) : clut;
    w[0] = *ot | 0x02000000u;
    w[1] = PORT_PIG_MARK;
    w[2] = (u32)turn;
    *ot = (u32)(uintptr_t)w;
    NEXT_PRIM = w + 3;
    turn = (turn + 1) % LISTS;
    return 1;
}
