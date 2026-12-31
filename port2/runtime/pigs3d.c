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

   Colours: the model's shades are grey and its palettes hold the hues, so each palette entry is given a part of the pig
   (skin, suit, vest...) and painted from the entry of the sprite's own palette for that part, read from VRAM when it is
   drawn; its brightness against the rest of the ramp stays the model's. */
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

/* Reads a 32-bit value from a file. */
static u32 rd32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }
/* Reads a 16-bit value with sign from a file. */
static int rd16(const u8 *p) { return (int16_t)(p[0] | p[1] << 8); }

/* Square root, without the maths library. */
float port_t3d_root(float a)
{
    union { float f; u32 i; } u = { a };
    if (a <= 0) return 0;
    u.i = (u.i >> 1) + 0x1FBD1DF5;
    for (int k = 0; k < 3; k++) u.f = (u.f + a / u.f) / 2;
    return u.f;
}
/* the model */
#define PARTS 18
#define MODELS 23
#define POSES 407
#define CLUTS 13
/* the texture, packed for one 64-word page: rows 104..151 of page 0x17, 144..230 of page 0x18, the palettes */
#define ROWS_A 48
#define ROWS_B 87
#define ROW_CLUT (ROWS_A + ROWS_B)
/* the open eye, texels 176..190 x 144..159 of page 0x18, painted anew EYE times as fine under the palettes, with the
   faces over it (LID rows more) and behind it (BACK columns), for the white to be whole there */
#define EYE 4
#define LID 8
#define BACK 12
#define EYE_CLUT 0x6D23
#define PAIN_CLUT 1             /* (none of the disc's) a second palette for that picture: the same eye squeezed shut in pain */
#define DOZE_CLUT 2             /* and the one for the sleeping eye's, a picture beside it */
#define EYE_W ((16 + BACK) * EYE)
#define ROW_EYE (ROW_CLUT + CLUTS)
/* each entry of the picture is a part of the open eye and a part of the shut one: what is there in each of the two */
enum { BLACK, HOOD, DIM = 5, LIGHT = 7, SKINS = 9, LINE, SHADE = 12, WHITE = 15 };
static const u8 EYE_IN[16][2] = {
    { BLACK, WHITE }, { HOOD, HOOD }, { WHITE, LINE }, { WHITE, SKINS }, { BLACK, LINE }, { DIM, WHITE }, { BLACK, SKINS }, { LIGHT, WHITE },
    { LINE, LINE }, { SKINS, SKINS }, { LINE, SKINS }, { DIM, LINE }, { DIM, SKINS }, { LIGHT, LINE }, { LIGHT, SKINS }, { WHITE, WHITE } };
typedef struct { short v[4][3]; u8 c[4][3], uv[4][2]; u8 clut, n; } Face;
typedef struct { Face *f; int n; } Mesh;
typedef struct { float root[3], rot[PARTS][4], scale[PARTS][3]; } Pose;   /* rot: quaternions (w, x, y, z) */
static Mesh mesh[MODELS];
static short tree[PARTS][4];
static Pose *poses;
static u16 tex[PORT_PIG_H][PORT_T3D_W];
static u16 cluts[CLUTS], colours[CLUTS][16];
static int clut_n, state;                          /* state: 0 not tried, 1 ready, -1 no */
static float ground;                               /* the feet under the model's origin */

/* Row of a palette in the texture, added if it is new. */
static int clut_row(u16 id)
{
    for (int i = 0; i < clut_n; i++) if (cluts[i] == id) return i;
    if (clut_n == CLUTS) return -1;
    cluts[clut_n] = id;
    return clut_n++;
}
#define SHAFT_CLUT 0x781F                          /* the fork's handle: one texel, its red is in the corners */

/* where a corner of those faces (texels of page 0x18, one for each side) is in the eye's picture */
static int over_eye(const u8 *t, int *x, int *y)
{
    static const signed char AT[14][4] = {
        { 79, 33, 14, -7 }, { 79, 45, 14, 6 }, { 82, 43, 9, 3 }, { 75, 43, 9, 3 }, { 84, 41, 5, 0 }, { 73, 41, 5, 0 },
        { 87, 44, 0, 4 }, { 70, 44, 0, 4 }, { 88, 50, 0, 12 }, { 69, 50, 0, 12 }, { 93, 45, -11, 5 }, { 64, 45, -11, 5 },
        { 88, 32, -6, -7 }, { 69, 32, -6, -7 } };
    for (int i = 0; i < 14; i++)
        if (t[0] == AT[i][0] && t[1] == 144 + AT[i][1]) {
            *x = AT[i][2];
            *y = AT[i][3];
            return 1;
        }
    return 0;
}

/* Reads the 3D parts of the pig. */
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
            u32 c0 = rd32(p), c1 = rd32(p + 4);
            u32 c[4] = { q ? c0 & 0xF0F0F0 : c0, q ? c0 << 4 & 0xF0F0F0 : c1 & 0xF0F0F0,
                         q ? c1 & 0xF0F0F0 : c1 << 4 & 0xF0F0F0, c1 << 4 & 0xF0F0F0 };
            const u8 *t[4] = { p + 8, p + 12, q ? p + 16 : p + 34, p + 18 };
            u16 id = (u16)rd16(p + 10);
            int row = clut_row(id), page = rd16(p + 14) & 31;
            if (row < 0 || (page != 0x17 && page != 0x18)) return 0;
            f->n = q ? 4 : 3;
            int x, y;
            if (i == 1 && !q && id == 0x6CE3 && over_eye(t[0], &x, &y) && over_eye(t[1], &x, &y) && over_eye(t[2], &x, &y)) {
                id = EYE_CLUT;
                if ((row = clut_row(id)) < 0) return 0;
            }
            f->clut = (u8)row;
            for (int j = 0; j < f->n; j++) {
                for (int a = 0; a < 3; a++) {
                    f->v[j][a] = (short)rd16(p + (q ? at4[j][a] : at3[j][a]));
                    f->c[j][a] = (u8)(c[j] >> 8 * a);
                }
                f->uv[j][0] = t[j][0];
                f->uv[j][1] = (u8)(page == 0x17 ? t[j][1] - 104 : t[j][1] - 144 + ROWS_A);
                if (id == SHAFT_CLUT) {
                    int l = f->c[j][0] * 2;
                    f->uv[j][0] = 252;
                    f->uv[j][1] = 0;
                    memset(f->c[j], l > 255 ? 255 : l, 3);
                } else if (id == EYE_CLUT) {
                    if (!over_eye(t[j], &x, &y)) x = t[j][0] - 176, y = t[j][1] - 144;
                    if (x < -BACK || x > 15 || y < -LID || y > 15) return 0;
                    f->uv[j][0] = (u8)((x + BACK) * EYE + EYE / 2);
                    f->uv[j][1] = (u8)(ROW_EYE + (y + LID) * EYE + EYE / 2);
                } else if (f->uv[j][1] >= ROW_CLUT) return 0;
            }
            p += q ? 44 : 36;
        }
    }
    return clut_row(PAIN_CLUT) >= 0 && clut_row(DOZE_CLUT) >= 0 && clut_n == CLUTS;
}

/* the disc's angles (X * Y * Z, 4096 = a turn) as a quaternion, and that as a matrix */
void port_t3d_turned(float *o, const float *r)
{
    float a = port_t3d_sine(r[0] / 2), A = port_t3d_sine(r[0] / 2 + 1024), b = port_t3d_sine(r[1] / 2), B = port_t3d_sine(r[1] / 2 + 1024),
          c = port_t3d_sine(r[2] / 2), C = port_t3d_sine(r[2] / 2 + 1024);
    o[0] = A * B * C - a * b * c;
    o[1] = a * B * C + A * b * c;
    o[2] = A * b * C - a * B * c;
    o[3] = A * B * c + a * b * C;
}

/* Turns a rotation into a matrix. */
void port_t3d_matrix(float (*o)[3], const float *q)
{
    float w = q[0], x = q[1], y = q[2], z = q[3];
    o[0][0] = 1 - 2 * (y * y + z * z), o[0][1] = 2 * (x * y - w * z), o[0][2] = 2 * (x * z + w * y);
    o[1][0] = 2 * (x * y + w * z), o[1][1] = 1 - 2 * (x * x + z * z), o[1][2] = 2 * (y * z - w * x);
    o[2][0] = 2 * (x * z - w * y), o[2][1] = 2 * (y * z + w * x), o[2][2] = 1 - 2 * (x * x + y * y);
}

/* Reads the poses of the pig. */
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
            port_t3d_turned(p->rot[i], t);
            for (int a = 0; a < 3; a++) p->scale[i][a] = fl & 0x40 ? (float)TWELVE() / 512.0f : 1.0f;
        }
    }
    return 1;
}

/* Finds how the parts of the pig are joined. */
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

/* Copies the pig's texture. */
static int load_texture(u16 (*v)[1024])
{
    for (int j = 0; j < ROWS_A; j++) memcpy(tex[j], &v[256 + 104 + j][448], 63 * 2);
    for (int j = 0; j < ROWS_B; j++) memcpy(tex[ROWS_A + j], &v[256 + 144 + j][512], 128);
    /* the vest open down the front, as in the first game's sprites, and no buttons: its texels are 96..125, 177..206, the front
       at the right; 9 is the suit, 13 the vest, 11 its edge */
    for (int y = 177; y <= 206; y++)
        for (int x = 110; x < 128; x++) {
            int edge = 122 - (y - 184) * 3 / 10, shift = (x & 3) * 4;
            u16 *w = &tex[ROWS_A + y - 144][x >> 2];
            int c = *w >> shift & 15, stone = x > 117 && y > 187 && y < 197;
            if (x > edge) c = 9;
            else if (x == edge && c == 13) c = 11;
            else if (stone) c = 13;
            *w = (u16)((*w & ~(15 << shift)) | c << shift);
        }
    /* the open eye: round and white, as in the first game's sprites, where the second game's has a frowning lid.  LINE goes round it
       (skin but for the winged pigs, whose sprites have it black), wider on the outer side.  Shut in pain the white narrows to a
       point by the snout, between two black lids.  Asleep the lid is halfway down over a white with a grey shadow, no pupil */
    for (int y = 0; y < (16 + LID) * EYE; y++)
        for (int x = 0; x < (16 + BACK) * EYE; x++) {
            float u = (x + 0.5f) / EYE - BACK, v = (y + 0.5f) / EYE - LID, a = (u - 6.2f) / 8.2f, b = (v - 7.8f) / 7,
                  c = (u - 11.5f) / 1.9f, d = (v - 9) / 2.3f, e = (u - 11.6f) / 0.6f, f = (v - 8.4f) / 0.7f,
                  g = (u - 5.8f) / 9.3f, h = (v - 7.8f) / 8, lid = (v < 8.6f ? 8.6f - v : v - 8.6f) - (13 - u) * 0.55f;
            float white = a * a + b * b, black = c * c + d * d,
                  hood = u < -3 ? -1.5f - (u + 3) * 0.1f : u < -0.5f ? -1.5f - (u + 3) * 0.8f : u < 7.7f ? -3.5f + (u + 0.5f) * 0.18f : -2;
            int ring = g * g + h * h < 1,
                open = v < hood ? HOOD : white > 1 ? ring ? LINE : SKINS : e * e + f * f < 1 ? LIGHT : black < 0.75f ? BLACK : black < 1 ? DIM : WHITE,
                shut = v < hood ? HOOD : !ring || lid > 1.3f ? SKINS : white > 1 || lid > 0 ? LINE : WHITE, i = 0;
            while (i < 15 && (EYE_IN[i][0] != open || EYE_IN[i][1] != shut)) i++;
            int doze = v < hood ? HOOD : !ring || v < 6 ? SKINS : white > 1 ? LINE : white > 0.8f && v > 9 ? DIM : v > 10.4f ? SHADE : WHITE;
            for (int k = 0; k < 2; k++) {
                int at = x + k * EYE_W;
                u16 *w = &tex[ROW_EYE + y][at >> 2];
                *w = (u16)((*w & ~(15 << (at & 3) * 4)) | (k ? doze : i) << (at & 3) * 4);
            }
        }
    tex[0][63] = (u16)(v[256 + 65][448 + 62] >> 8 & 15);       /* the handle's texel (250, 65), at (252, 0) */
    for (int i = 0; i < clut_n; i++) memcpy(colours[i], &v[cluts[i] >> 6 & 511][(cluts[i] & 63) * 16], 32);
    const u16 *eye = &v[EYE_CLUT >> 6 & 511][(EYE_CLUT & 63) * 16];
    for (int i = 0; i < clut_n; i++)
        for (int k = 0; k < 16 && (cluts[i] == EYE_CLUT || cluts[i] == PAIN_CLUT || cluts[i] == DOZE_CLUT); k++) {
            int in = cluts[i] == DOZE_CLUT ? k == LINE ? SKINS : k : EYE_IN[k][cluts[i] == PAIN_CLUT];
            colours[i][k] = eye[in != LINE ? in : EYE_IN[k][0] == LINE ? SKINS : BLACK];
        }
    return 1;
}

/* lean: the second game's pig never flies; leaning forward it does, with the head up and the fork level */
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
        port_t3d_matrix(r, p->rot[i]);
        for (int a = 0; a < 3; a++) for (int k = 0; k < 3; k++) r[a][k] *= p->scale[i][k];
        port_t3d_mul(rot[i], up < 0 ? base : rot[up], r);
        if (lean > 0 && (i == 1 || i == 15)) {
            memcpy(r, rot[i], sizeof r);
            port_t3d_mul(rot[i], back[i == 15], r);
        }
        for (int a = 0; a < 3; a++) {
            const float *q = up < 0 ? base[a] : rot[up][a];
            float r0 = up < 0 ? q[0] * p->root[0] + q[1] * p->root[1] + q[2] * p->root[2] : pos[up][a];
            pos[i][a] = q[0] * tree[i][1] + q[1] * tree[i][2] + q[2] * tree[i][3] + r0;
        }
    }
}

/* the wings, on the body wherever it is by now: large, and spread to the sides (degrees) for them to
   show from the front too; back: turned away from the head */
static void wings(const Pose *p, float size, float spread, float back, float (*rot)[3][3], float (*pos)[3])
{
    for (int i = 16; i < PARTS; i++) {
        float r[3][3], out[3][3], e[3] = { 0, (i == 16 ? -spread : spread) * 4096 / 360, back * 4096 / 360 };
        port_t3d_matrix(r, p->rot[i]);
        for (int a = 0; a < 3; a++) for (int k = 0; k < 3; k++) r[a][k] *= p->scale[i][k] * size;
        port_t3d_euler(out, e);
        port_t3d_mul(r, out, r);
        port_t3d_mul(rot[i], rot[0], r);
        for (int a = 0; a < 3; a++) pos[i][a] = pos[0][a] + rot[0][a][0] * tree[i][1] + rot[0][a][1] * tree[i][2] + rot[0][a][2] * tree[i][3];
    }
}

/* Loads the pig from the files of Tomba! 2. */
static int load(void)
{
    unsigned xs = 0, is = 0, ds = 0, gs = 0;
    u32 ok = 0;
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
             && port_t3d_images(g + rd32(r), rd32(r + 4) - rd32(r), v) && port_t3d_images(g + rd32(w), rd32(w + 4) - rd32(w), v)
             && load_texture(v);
    }
    if (ok) {                                      /* the ground: the lowest corner of the figure standing */
        float rot[PARTS][3][3], pos[PARTS][3];
        figure(&poses[8], 0, 0, rot, pos);
        ground = 0;
        for (int i = 0; i < 15; i++)
            for (int f = 0; f < mesh[i].n; f++)
                for (int j = 0; j < mesh[i].f[f].n; j++) {
                    const short *c = mesh[i].f[f].v[j];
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
enum { KEEP, SUIT, VEST, GLOVE, SKIN, SNOUT, METAL, HANDLE, WING, PAINTS };
/* entry of the sprite's palette for each part, and how bright against it, in 1/16 */
static const u8 PINK[PAINTS][2] = { { 0, 0 }, { 9, 17 }, { 15, 17 }, { 11, 16 }, { 2, 17 }, { 8, 17 }, { 11, 14 }, { 3, 16 }, { 8, 16 } },
                PURPLE[PAINTS][2] = { { 0, 0 }, { 7, 17 }, { 8, 17 }, { 12, 17 }, { 4, 19 }, { 7, 15 }, { 2, 14 }, { 5, 16 }, { 14, 17 } };
/* the part an entry of the model's palettes belongs to, and the brightness (of 31) that stands for the paint's own */
static int paint_of(u16 id, int r, int g, int b, int *full)
{
    int purple = b > r && r > g;
    *full = 31;
    switch (id) {
    case 0x68DF: *full = 21; return METAL;
    case SHAFT_CLUT: *full = 0; return HANDLE;
    case 0x6DA3: *full = purple ? 20 : 28; return purple ? SUIT : WING;
    case 0x7B1F: return GLOVE;
    case 0x7C5F: return SKIN;
    case 0x7C1F: return r == g && g == b ? KEEP : SNOUT;
    case 0x6CA3: *full = purple ? 25 : 30; return purple ? SUIT : GLOVE;
    case 0x6D63:
        if (r > b) return VEST;
        *full = r > 12 ? 25 : 38;                  /* (the stones of the vest: dark red) */
        return r > 12 ? SUIT : VEST;
    case EYE_CLUT: case PAIN_CLUT: case DOZE_CLUT: /* the open eyes: the blue line round them is skin, entry 1 the hood */
        if (b - r > 5) {
            *full = b;
            return r ? SKIN : SUIT;
        }
        return r - b > 6 ? SKIN : KEEP;
    case 0x6CE3: *full = purple ? 25 : 31; return purple ? SUIT : SKIN;
    default: return r - b > 6 ? SKIN : KEEP;       /* the eyes shut and in pain */
    }
}

#define LISTS 64
static PortT3dTri *pool;                           /* LISTS x PORT_PIG_TRIS */
static struct { int n; u8 purple, spun; u16 clut; } list[LISTS];
static int turn;

/* spun: turned over since the picture before (--fps: a straight line between the two would fold it up) */
int port_pigs3d_spun(unsigned i) { return i < LISTS && list[i].spun; }
/* The triangles of a pig that has been asked for. */
const PortT3dTri *port_pigs3d_list(unsigned i, int *n, unsigned *clut)
{
    if (i >= LISTS || !pool) return 0;
    *n = list[i].n;
    *clut = list[i].clut;
    return pool + i * PORT_PIG_TRIS;
}
/* The texture of a pig, with the colours of its kind. */
const unsigned short *port_pigs3d_texture(unsigned i, const unsigned short *clut)
{
    const u8 (*how)[2] = list[i].purple ? PURPLE : PINK;
    for (int k = 0; k < CLUTS; k++)
        for (int j = 0; j < 16; j++) {
            u16 was = colours[k][j], *to = &tex[ROW_CLUT + k][j];
            int c[3] = { was & 31, was >> 5 & 31, was >> 10 & 31 }, full, out = 0;
            int part = paint_of(cluts[k], c[0], c[1], c[2], &full), top = c[0] > c[1] ? c[0] : c[1];
            *to = was;
            if (list[i].purple && (cluts[k] == EYE_CLUT ? EYE_IN[j][0] == LINE : cluts[k] == PAIN_CLUT ? EYE_IN[j][1] == LINE : cluts[k] == DOZE_CLUT && j == LINE)) *to = 0x0421, part = KEEP;
            if (part == KEEP || !was) continue;
            if (c[2] > top) top = c[2];
            for (int a = 0; a < 3; a++) {
                int p = clut[how[part][0]] >> 5 * a & 31;
                p = full ? p * top * how[part][1] / (full * 16) : p;
                out |= (p > 31 ? 31 : p) << 5 * a;
            }
            *to = (u16)(out ? out : 0x0421);
        }
    return &tex[0][0];
}

/* ------------------------------------------------------------------ which poses for which frame */
enum { KOMA = 1, MOUNT, TOWN, WINGS };             /* families of sprite banks */
enum { LOOP, ONCE, FREE };
enum { EYES, PAIN, SHUT };
enum { NONE, FORK };
enum { ANGRY = 367 };                               /* arms out, feet to the ground */
#define UP 360
#define CRAWL 188
#define CREEPS 189
#define PRONE 239
#define LYING 1000                                 /* no pose of the second game's: a line of LIE */
enum { L_THROWN = 0, L_LAND = 2, L_RIDDEN = 6, L_ROCK = 8, L_DOZE = 10, L_ASLEEP = 12, L_CRAWL = 15, L_AWAKE = 19, L_UP = 22, L_FLAT = 26, L_DIVE = 27, L_FALL = 30, LIES };
enum { FEET, LOW, TOP, MID };                      /* what is lined up with the sprite: the ground, its lowest point, its top
                                                      (Tomba is on it), its middle */
typedef struct { u8 family, f0, f1, mode; short k0, k1; u8 rate; short yaw; u8 face, held, place; short lean, fork, look[4], sink; } Map;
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

/* Tilts a rotation forwards or backwards. */
static void pitch(float *p, float angle)
{
    float t[3] = { 0, 0, angle }, q[4], n[4];
    port_t3d_turned(q, t);
    n[0] = q[0] * p[0] - q[3] * p[3];
    n[1] = q[0] * p[1] - q[3] * p[2];
    n[2] = q[0] * p[2] + q[3] * p[1];
    n[3] = q[0] * p[3] + q[3] * p[0];
    memcpy(p, n, sizeof n);
}

/* Mixes two poses. */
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
        len = len > 0 ? 1 / port_t3d_root(len) : 1;
        for (int k = 0; k < 4; k++) o->rot[i][k] = r[k] * len;
        for (int k = 0; k < 3; k++) o->scale[i][k] = a->scale[i][k] + (b->scale[i][k] - a->scale[i][k]) * t;
    }
}

/* creeping (frames 70 to 81 of KOMA): the second game's pig never does it, so its twelve drawings are laid down here, one line
   each, and followed in between.  In the mesh's units, x ahead, y down, in degrees: the twist of the body (above 0 the near hip
   goes ahead), the head's nod, how far the near hand is ahead, then for the near and the far foot its place under the body, its
   height over the ground and how far the heel is up */
static const signed char CREEP[12][9] = {
    { -20,  0, -12,   -55,  0,  0,    44,  0,  0 },
    { -23, 14, -20,   -58,  0,  0,    45,  0,  0 },
    { -20,  2, -14,   -62,  4, 18,    40,  0,  0 },
    {  -8,  0,  14,   -64, 24, 72,    12,  0,  0 },
    {  -2, 12,   4,   -44, 22, 48,   -18,  0,  0 },
    {   8,  0,  10,    -8, 14, 12,   -45,  0,  0 },
    {  22,  2,  26,    30,  0,  0,   -62,  0,  0 },
    {  25, 14,  16,    32,  0,  0,   -66,  0,  0 },
    {  22,  2,  24,    34,  0,  0,   -70,  4, 18 },
    {   8,  0,  10,     6,  0,  0,   -68, 24, 72 },
    {   0, 12,   2,   -20,  0,  0,   -46, 22, 48 },
    { -10,  0,  12,   -42,  0,  0,     0, 14, 12 },
};
#define DEGREES (4096 / 360.0f)
/* a turn about the vertical (above 0: x goes away from side `n`), then about z (above 0: down ahead) */
static void bent(float (*o)[3], float twist, float down, float n)
{
    float s = port_t3d_sine(twist * DEGREES) * n, c = port_t3d_sine(twist * DEGREES + 1024),
          b = port_t3d_sine(down * DEGREES), d = port_t3d_sine(down * DEGREES + 1024);
    o[0][0] = c * d, o[0][1] = -c * b, o[0][2] = s;
    o[1][0] = b, o[1][1] = d, o[1][2] = 0;
    o[2][0] = -s * d, o[2][1] = s * b, o[2][2] = c;
}

/* a limb that lies along its z (`along` 1) or against it (-1), pointed at x, y, z */
static void pointed(float (*o)[3], float x, float y, float z, float along)
{
    float l = along / port_t3d_root(x * x + y * y + z * z), w[3] = { x * l, y * l, z * l }, u[3], v[3], k;
    v[0] = -w[1] * w[0], v[1] = 1 - w[1] * w[1], v[2] = -w[1] * w[2];         /* its y as near to down as it goes */
    k = 1 / port_t3d_root(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    for (int a = 0; a < 3; a++) v[a] *= k;
    u[0] = v[1] * w[2] - v[2] * w[1], u[1] = v[2] * w[0] - v[0] * w[2], u[2] = v[0] * w[1] - v[1] * w[0];
    for (int a = 0; a < 3; a++) o[a][0] = u[a], o[a][1] = v[a], o[a][2] = w[a];
}

/* Moves a point with a part of the pig. */
static void on(float *o, const float *p, float (*r)[3], float x, float y, float z)
{
    for (int a = 0; a < 3; a++) o[a] = p[a] + r[a][0] * x + r[a][1] * y + r[a][2] * z;
}

/* the parts r, p, `share` of them over what is there */
static void lay(float (*r)[3][3], float (*p)[3], float share, float yaw, float (*rot)[3][3], float (*pos)[3])
{
    float base[3][3], turn[3] = { 0, yaw, 0 };
    port_t3d_euler(base, turn);
    for (int i = 0; i < 16; i++) {
        float m[3][3], q[3];
        for (int a = 0; a < 3; a++) q[a] = base[a][0] * p[i][0] + base[a][1] * p[i][1] + base[a][2] * p[i][2];
        port_t3d_mul(m, base, r[i]);
        for (int a = 0; a < 3; a++) {
            pos[i][a] += (q[a] - pos[i][a]) * share;
            for (int k = 0; k < 3; k++) rot[i][a][k] += (m[a][k] - rot[i][a][k]) * share;
        }
    }
}

/* a thigh (part i) from the hip to the foot's joint, whatever its length */
static void thigh(int i, const float *hip, const float *foot, float (*r)[3][3], float (*p)[3])
{
    float d[3], l = 0;
    for (int a = 0; a < 3; a++) d[a] = foot[a] - hip[a], l += d[a] * d[a];
    l = port_t3d_root(l);
    for (int a = 0; a < 3; a++) d[a] /= l;
    float x[3] = { d[1], -d[0], 0 }, k = 1 / port_t3d_root(x[0] * x[0] + x[1] * x[1] + 1e-6f), y = l / 42;
    x[0] *= k, x[1] *= k;
    for (int a = 0; a < 3; a++) r[i][a][0] = x[a], r[i][a][1] = d[a] * y, p[i][a] = hip[a], p[i + 1][a] = foot[a];
    r[i][0][2] = x[1] * d[2], r[i][1][2] = -x[0] * d[2], r[i][2][2] = x[0] * d[1] - x[1] * d[0];
}

/* the ears, up from a head turned by `twist` */
static void ears(float twist, float down, float n, float (*r)[3][3], float (*p)[3])
{
    float stand[PARTS][3][3], at0[PARTS][3], b[3][3];
    figure(&poses[8], 0, 0, stand, at0);
    bent(b, twist, down, n);
    for (int i = 2; i < 4; i++) {
        port_t3d_mul(r[i], b, stand[i]);
        on(p[i], p[1], r[1], tree[i][1], tree[i][2], tree[i][3]);
    }
}

/* the whole figure at `at` (0 to 12) of CREEP, `share` of it over what is there; n: which of the mesh's sides is the near one */
static void creep(float at, float share, float yaw, float n, float (*rot)[3][3], float (*pos)[3])
{
    float c[9], r[PARTS][3][3], p[PARTS][3], hips[3][3];
    int i0 = (int)at % 12, i1 = (i0 + 1) % 12, near = n > 0 ? 11 : 13, arm = n > 0 ? 7 : 4;
    at -= (float)(int)at;
    for (int i = 0; i < 9; i++) c[i] = (float)CREEP[i0][i] * (1 - at) + (float)CREEP[i1][i] * at;
    memcpy(r, rot, sizeof r);
    memcpy(p, pos, sizeof p);
    p[0][0] = 0, p[0][1] = 2 + c[1] * 0.3f, p[0][2] = 0;
    bent(r[0], c[0], 101, n);
    on(p[1], p[0], r[0], tree[1][1], tree[1][2], 0);
    p[1][1] += c[1] * 0.6f;
    bent(r[1], c[0] * 0.8f - 14, 29 + c[1], n);
    ears(c[0], -18 + c[1] * 1.5f, n, r, p);
    for (int h = 0; h < 2; h++) {                              /* the near arm along the side, the far one at the fork */
        int i = h ? 11 - arm : arm;
        float z = h ? -n : n, along = i == 7 ? 1 : -1;
        on(p[i], p[0], r[0], tree[i][1], tree[i][2], tree[i][3]);
        if (h) pointed(r[i], 0.25f, 0.8f, 0.4f * z, along), pointed(r[i + 1], 0.97f, 0.12f, -0.1f * z, along);
        else pointed(r[i], c[2] / 60 - 0.35f, 0.1f, 0.8f * z, along), pointed(r[i + 1], c[2] / 60 - 0.9f, 0.05f, 0.15f * z, along);
        memcpy(r[i + 2], r[i + 1], sizeof r[i]);
        on(p[i + 1], p[i], r[i], 0, 0, 35 * along);
        on(p[i + 2], p[i + 1], r[i + 1], 0, 0, 35 * along);
    }
    bent(hips, c[0] * 1.2f, 0, n);
    for (int h = 0; h < 2; h++) {                              /* the legs: the foot where it is put, the thigh up to the hip */
        int i = h ? 24 - near : near;
        const float *f = c + 3 + 3 * h;
        float z = h ? -n : n, foot[3] = { f[0], ground - 30 - f[1], 40 * z }, hip[3] = { -12, 26, 0 };
        on(hip, hip, hips, 0, 0, 44 * z);
        thigh(i, hip, foot, r, p);
        bent(r[i + 1], c[0] * 0.5f, f[2], n);
    }
    p[15][0] = 76, p[15][1] = -12 + c[1] * 0.3f, p[15][2] = -58 * n;
    lay(r, p, share, yaw, rot, pos);
}

/* lying on the belly (KOMA's frames 83 to 112 and 181): the second game's pig props itself on its arms, so these drawings are
   laid down here too, one line each.  In the mesh's units and degrees: how far the body is tipped forward (90 is flat, more has
   the rump up) and twisted, its height over the floor; the head's turn (above 0 away, below 0 to the screen), nod, height of the
   chin and place ahead; the ears; how far ahead the near and the far hand are (100 is all the way, below 0 back); the feet's
   place, height and turn (180 is the sole up), the far foot's own place, and how far the head
   is out to the near side */
#define LIE_N 15
static const short LIE[LIES][LIE_N] = {
    {  114,    0,   10,  -14,   14,    0,   64,    0,   20,   20,  -62,    8,   70,  -68 },      /* 83, 84 */
    {  116,    0,   10,  -14,   18,    0,   64,    0,   20,   20,  -62,    8,   70,  -68 },
    {  116,    0,    0,  -12,    0,    0,   66,    0,   60,   70,  -95,  110,  200, -101 },      /* 89 to 92 */
    {  134,    0,    0,  -12,    0,    0,   66,    0,   60,   70,  -66,  135,  225,  -72 },
    {  146,    0,    0,  -12,    0,    0,   66,    0,   60,   70,  -34,  150,  245,  -40 },
    {  103,    0,    0,   -6,    0,    0,   68,    0,   50,   70,  -98,    0,  150, -104 },
    {  101,    0,    0,  -28,    8,    0,   66,   10,  -80,   70, -100,    0,  150, -106 },      /* 93, 94 */
    {  114,    4,    4,  -28,   10,    0,   64,    0,  -40,   70, -100,    0,  125, -106 },
    {   82,    0,    0,  -10,  -26,   34,   70,  -10,  -80,  -80, -115,   34,  190, -121 },      /* 95, 96 */
    {   66,    0,    0,  -10,  -44,   70,   62,  -16,  -80,  -80, -100,   85,  215, -106 },
    {  102,  -10,    0,  -36,    5,    0,   68,    8,   35,  100,  -84,    0,  150,  -90 },      /* 97, 98 */
    {  102,  -10,    0,  -36,    5,    0,   68,   28,   35,  100,  -84,    0,  150,  -90 },
    {  101,   -4,    0,  -16,    3,    0,   68,   22,   35,   70,  -84,    0,  150,  -90 },      /* 99 to 101, breathing */
    {  104,   -4,    1,  -16,    3,    0,   68,   22,   35,   70,  -84,    0,  150,  -90 },
    {  109,   -4,    2,  -16,    3,    0,   68,   18,   35,   70,  -84,    0,  150,  -90 },
    {  109,  -10,    0,  -24,    6,    2,   58,    0,   42,  135,  -70,    0,  140, -128 },      /* 102 to 105, crawling: the far hand and the near knee, then the near hand and the far knee */
    {  111,    2,    4,    2,    4,    6,   58,    0,   45,   85,  -88,    2,  146, -112 },
    {  111,   14,    4,   18,    2,   12,   56,    0,   95,   30, -112,    2,  152,  -90 },
    {  109,   22,    0,   30,    2,   16,   54,    0,  140,   10, -132,    0,  156,  -72 },
    {  102,    0,    0,  -10,    2,    0,   68,    5,   35,   70,  -94,    0,  150, -100 },      /* 106 to 108 */
    {  102,   -6,    0,  -86,    0,    0,   76,    0,  -50,   70,  -94,    0,  150, -100 },
    {  102,   -8,    0, -124,    6,    0,   66,    0,  -60,   70,  -94,    0,  150, -100 },
    {   92,    0,    0,  -14,   -4,   46,   62,   34,   30,   70,  -86,    0,  150,  -92 },      /* 109 to 112, the head up */
    {   94,   -4,    0, -122,    0,   14,   66,   34,  -60,   70,  -86,    0,  150,  -92 },
    {   94,   -4,    0,  -86,    0,   12,   74,   34,  -50,   70,  -86,    0,  150,  -92 },
    {   93,    0,    0,  -16,    0,   26,   64,   34,   30,   70,  -86,    0,  150,  -92 },
    {  102,    0,    0,  -14,   12,    0,   68,   20,   40,   70,  -92,    0,  150,  -98 },      /* 181 */
    {  108,    0,   28,  -44,    0,    0,   66,    0,  -20,   20,  -95,   48,  150, -100,   20 },      /* the winged one's 26 to 29: Tomba on its back, it goes down head first */
    {  120,    0,   46,  -48,    4,    0,   64,    0,    0,   30,  -84,   76,  160,  -90,   32 },
    {  130,    0,   58,  -50,    6,    0,   62,    0,   20,   45,  -74,   98,  174,  -80,   40 },
    {  136,    0,   64,  -50,    6,    0,   60,    0,   40,   60,  -64,  110,  186,  -70,   46 },
};
#define SQUASH 0.88f            /* the belly against the floor */

/* how far under its joint a part turned as `r` reaches */
static float under(int i, float (*r)[3])
{
    float y = -1e9f;
    for (int f = 0; f < mesh[i].n; f++)
        for (int j = 0; j < mesh[i].f[f].n; j++) {
            const short *v = mesh[i].f[f].v[j];
            float h = r[1][0] * v[0] + r[1][1] * v[1] + r[1][2] * v[2];
            if (h > y) y = h;
        }
    return y;
}

/* the figure lying as in `c`, a line of LIE or between two */
static void lie(const float *c, float share, float yaw, float n, float (*rot)[3][3], float (*pos)[3])
{
    float r[PARTS][3][3], p[PARTS][3];
    int near = n > 0 ? 11 : 13, arm = n > 0 ? 7 : 4;
    memcpy(r, rot, sizeof r);
    memcpy(p, pos, sizeof p);
    bent(r[0], c[1], c[0], n);
    for (int a = 0; a < 3; a++) r[0][a][0] *= SQUASH;
    p[0][0] = -36, p[0][1] = ground - under(0, r[0]) - c[2], p[0][2] = 0;
    bent(r[1], c[3], c[4], n);
    p[1][0] = c[6], p[1][1] = ground - under(1, r[1]) - c[5], p[1][2] = c[14] * n;
    ears(c[3], c[7], n, r, p);
    for (int h = 0; h < 2; h++) {
        int i = h ? 11 - arm : arm;
        float z = h ? -n : n, along = i == 7 ? 1 : -1, x = c[8 + h] / 100, far = x > 0.7f ? x - 0.7f : 0;
        on(p[i], p[0], r[0], tree[i][1], tree[i][2] - 40 * far, tree[i][3] + 8 * along);    /* (stretched, the shoulder goes along) */
        pointed(r[i], x * 0.5f, 0.75f - 0.6f * far, 0.5f * z, along);
        pointed(r[i + 1], x, 0.35f, 0.1f * z, along);
        pointed(r[i + 2], x, 0.2f, 0.25f * z, along);
        for (int k = 0; k < 2; k++) on(p[i + k + 1], p[i + k], r[i + k], 0, 0, 35 * along);
        for (int k = 1; k < 3; k++) {
            float low = ground - under(i + k, r[i + k]);
            if (p[i + k][1] > low) p[i + k][1] = low;
        }
    }
    for (int h = 0; h < 2; h++) {
        int i = h ? 24 - near : near;
        float z = h ? -n : n, hip[3], foot[3];
        on(hip, p[0], r[0], 0, 34, 40 * z);
        bent(r[i + 1], c[1], c[12] + 8 * (float)h, n);
        foot[0] = c[h ? 13 : 10], foot[1] = ground - under(i + 1, r[i + 1]) - c[11], foot[2] = 44 * z;
        thigh(i, hip, foot, r, p);
    }
    lay(r, p, share, yaw, rot, pos);
}

#define SCALE 0.162f            /* pixels per unit of the second game's: as tall as the sprites, crown to feet */
#define FORK_SIZE 0.8f
#define FAR_AWAY 1500.0f        /* the eye's distance, for a little perspective within the figure */
#define PIGS 32
static struct Pig {
    const void *o;
    const Map *m;
    int frame, shown;
    float tick, blend, yaw, lean, off, ang, fork, creep, at, flat, look, spread, line[LIE_N];
    int flip, mirror;
    Pose from, now;
} pigs[PIGS];

/* Sorts the triangles by distance. */
static int nearer(const void *a, const void *b)
{
    float d = ((const PortT3dTri *)b)->z - ((const PortT3dTri *)a)->z;
    return d < 0 ? -1 : d > 0;
}

/* research: PORT_PIG_SHOW=FRAME holds every pig still from FRAME on and shows the frames of its bank one
   after the other, 8 pictures each, with and without --pigs3d, to compare the sprite and the model */
static void show_all(u8 *o)
{
    static int from = -1;
    static u8 *who[8], at[8][12];
    int i = 0;
    static short step[4] = { 0, 0, 0, 0x3008 };
    if (from < 0) from = getenv("PORT_PIG_SHOW") ? atoi(getenv("PORT_PIG_SHOW")) : 0;
    if (!from || port_frame < from) return;
    if (!family(*(const u8 *const *)(o + 0x3c)) && !port_birds3d_is(*(const u8 *const *)(o + 0x3c))) return;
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
    *(short *)(o + 0x2c) = (short)(0x3008 - (port_frame - from) % 8);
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
    if (port_birds3d_draw(obj, xy, z, size)) return 1;          /* (--birds3d comes in by the same hooks) */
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
    if (fam == WINGS) clut &= (u16)~0x40;                      /* (its parts take two palettes; the colours are the upper one's) */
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
    int caught = 0;                                /* Tomba is on it from this picture on: it is under him at once */
    if (s->m != m) {
        /* (the same poses go on over a change of frames) */
        if (!s->m || s->m->k0 != m->k0 || s->m->mode != m->mode) {
            s->from = s->now;
            s->blend = fresh ? 1 : 0;
            s->tick = 0;
        }
        if (m->k0 == LYING && (m->k1 == L_RIDDEN || m->k1 == L_DIVE) && s->m) caught = 1;
        s->m = m;
    }

    /* the pose */
    Pose want;
    int dir = m->k1 < m->k0 ? -1 : 1, n = (m->k1 - m->k0) * dir + 1;
    float at;
    if (m->k0 == LYING) at = 0;
    else if (m->mode == FREE) {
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
    if (m->k0 == LYING) want = poses[PRONE];
    else mix(&want, &poses[m->k0 + dir * a], &poses[m->k0 + dir * b], at);
    if (s->blend < 1) {
        s->blend += 0.2f;
        if (s->blend > 1) s->blend = 1;
        mix(&want, &s->from, &want, s->blend);
    }
    s->now = want;
    int creeps = m->k0 == CRAWL && m->k1 == CREEPS;
    if (creeps) {                                  /* half way through the time of a drawing it is in that drawing's pose */
        int dur = (u16)step[3] & 0x3FFF, gone = dur - *(const short *)(o + 0x2c), d = dur > 8 ? 8 : dur;
        s->at = m->f1 - m->f0 < 11 ? 0 : (float)(fr - m->f0) + 11.5f + (d > 0 && gone > 0 ? gone >= d ? dur > 8 ? 0.5f : 1 : (float)gone / (float)d : 0);
    }
    s->creep = fresh ? (float)creeps : creeps ? s->creep + 0.2f : s->creep - 0.2f;
    if (s->creep > 1) s->creep = 1;
    if (s->creep < 0) s->creep = 0;
    if (m->k0 == LYING) {                          /* from one drawing's line to the next in a few pictures, in whatever order */
        const short *to = LIE[m->k1 + fr - m->f0];
        for (int i = 0; i < LIE_N; i++) s->line[i] = s->flat > 0 && !caught ? s->line[i] + ((float)to[i] - s->line[i]) * 0.3f : (float)to[i];
    }
    s->flat = fresh || caught ? (float)(m->k0 == LYING) : m->k0 == LYING ? s->flat + 0.25f : s->flat - 0.25f;
    if (s->flat > 1) s->flat = 1;
    if (s->flat < 0) s->flat = 0;
    if (m->k0 == CRAWL) {                          /* crouching: bent forward on standing legs */
        for (int i = 10; i < 15; i++) memcpy(want.rot[i], poses[8].rot[i], sizeof want.rot[i]);
        pitch(want.rot[0], 90);
    }
    if (m->k0 == PRONE) {                          /* lying: the head up on its chin, the arms ahead */
        pitch(want.rot[1], -620);
        pitch(want.rot[4], -700);
        pitch(want.rot[7], -700);
    }
    if (m->yaw < 0)                                /* seen from behind: the ears up, or the head hides them */
        for (int i = 2; i < 4; i++) memcpy(want.rot[i], poses[8].rot[i], sizeof want.rot[i]);

    /* the way it faces (the sprites look left); a turn goes past the screen side */
    int front = m->yaw == 1024 || m->yaw == -1024, flip = front && !(o[0x2e] & 1), mirror = front || o[0x2e] & 1;     /* face on or from behind: the picture itself is turned over, as the sprite is */
    float yaw = mirror ? 2048.0f - m->yaw : m->yaw, look = m->look[fr - m->f0 < 4 ? fr - m->f0 : 3];
    if (mirror && !front) look = -look;
    if (fresh || caught || flip != s->flip || (m->k0 == LYING && mirror != s->mirror)) {     /* (on the ground it does not turn round, it is the other way at once) */
        s->look = look;
        s->flip = flip;
        s->yaw = yaw;
        s->lean = m->lean;
    }
    s->mirror = mirror;
    s->lean += (m->lean - s->lean) * 0.2f;
    while (yaw - s->yaw > 2100) s->yaw += 4096;
    while (yaw - s->yaw < -2100) s->yaw -= 4096;
    s->yaw += (yaw - s->yaw) * 0.25f;
    s->look += (look - s->look) * 0.3f;

    float rot[PARTS][3][3], pos[PARTS][3], scale = SCALE * (float)size / 4096.0f, top = 1e9f, bottom = -1e9f;
    figure(&want, s->yaw, s->lean, rot, pos);
    if (m->k0 == ANGRY)                            /* the legs apart, each out to its side */
        for (int i = 11; i < 15; i += 2) {
            float e[3] = { 0, 0, (pos[i][0] > pos[10][0] ? -1 : 1) * s->look * 4096 / 360 }, r[3][3], d[3];
            port_t3d_euler(r, e);
            for (int a = 0; a < 3; a++) d[a] = pos[i + 1][a] - pos[i][a];
            for (int a = 0; a < 3; a++) pos[i + 1][a] = pos[i][a] + r[a][0] * d[0] + r[a][1] * d[1] + r[a][2] * d[2];
            port_t3d_mul(rot[i], r, rot[i]);
            port_t3d_mul(rot[i + 1], r, rot[i + 1]);
        }
    else if (s->look > 1 || s->look < -1) {        /* the head turned on the body */
        float e[3] = { 0, s->look, 0 }, r[3][3];
        port_t3d_euler(r, e);
        for (int i = 1; i < 4; i++) {
            float d[3];
            for (int a = 0; a < 3; a++) d[a] = pos[i][a] - pos[1][a];
            for (int a = 0; a < 3; a++) pos[i][a] = pos[1][a] + r[a][0] * d[0] + r[a][1] * d[1] + r[a][2] * d[2];
            port_t3d_mul(rot[i], r, rot[i]);
        }
    }
    if (s->flat > 0) lie(s->line, s->flat, s->yaw, mirror ? 1 : -1, rot, pos);
    if (s->creep > 0) creep(s->at, s->creep, s->yaw, mirror ? 1 : -1, rot, pos);
    if (fam == WINGS) {
        s->spread += ((front || m->k0 == LYING ? 65.0f : 20.0f) - s->spread) * (fresh ? 1 : 0.25f);
        wings(m->k0 == LYING ? &poses[8] : &want, (m->k0 == LYING ? 1.8f : 1.35f) + s->lean / 2000, s->spread, m->k0 == LYING ? -50 : 0, rot, pos);
    }
    if (m->fork) {                                 /* the fork as in the sprite: flat to the screen */
        float side = mirror ? 1.0f : -1.0f, to = m->fork == UP ? 0 : side * (float)m->fork * 4096 / 360, e[3] = { 0, 0, 0 }, up;
        int carried = m->fork > 0 && m->fork != UP;
        e[1] = side * (carried ? -330 : 160);
        if (fresh || caught) s->fork = to;
        s->fork += (to - s->fork) * 0.25f;
        e[2] = s->fork;
        port_t3d_euler(rot[15], e);
        up = 58;
        if (m->fork == UP) pos[15][1] = ground - 115 * FORK_SIZE - (m->sink ? 35 : 0), pos[15][0] -= side * 24;
        if (!carried) pos[15][2] = -85;                    /* in front of the pig */
        else if (!creeps) for (int k = 0; k < 3; k++) pos[15][k] -= rot[15][k][1] * up;     /* over the shoulder */
    }
    for (int a = 0; a < 3; a++) for (int k = 0; k < 3; k++) rot[15][a][k] *= FORK_SIZE + s->creep * 0.15f;
    PortT3dTri *t = pool + turn * PORT_PIG_TRIS;
    int count = 0, open = clut_row(EYE_CLUT), other = clut_row(m->face == SHUT ? DOZE_CLUT : PAIN_CLUT);
    for (int i = 0; i < PARTS; i++) {
        if (i >= 16 && fam != WINGS) continue;                 /* only the flying ones have wings here */
        if (i == 15 && m->held == NONE) continue;
        if (i > 10 && i < 15 && m->sink) continue;             /* behind the rock: they came out under it */
        const Mesh *g = &mesh[i == 9 && m->held == NONE ? 18 : i];
        for (int f = 0; f < g->n; f++) {
            const Face *c = &g->f[f];
            int face = m->face != EYES && c->clut == open;     /* an eye, and not the open one */
            float p[4][3];
            for (int j = 0; j < c->n; j++) {
                for (int k = 0; k < 3; k++)
                    p[j][k] = rot[i][k][0] * c->v[j][0] + rot[i][k][1] * c->v[j][1] + rot[i][k][2] * c->v[j][2] + pos[i][k];
                float k = scale * FAR_AWAY / (FAR_AWAY + p[j][2]);
                p[j][0] *= flip ? -k : k;
                p[j][1] *= k;
                if (i < 15) {
                    if (p[j][1] < top) top = p[j][1];
                    if (p[j][1] > bottom) bottom = p[j][1];
                }
            }
            for (int h = 0; h < c->n - 2 && count < PORT_PIG_TRIS; h++) {
                static const u8 half[2][3] = { { 0, 1, 2 }, { 1, 3, 2 } };
                const u8 *e = half[h];
                float *A = p[e[0]], *B = p[e[1]], *C = p[e[2]];
                if (((B[0] - A[0]) * (C[1] - A[1]) - (B[1] - A[1]) * (C[0] - A[0]) <= 0) != flip) continue;
                PortT3dTri *r = &t[count++];
                r->z = (A[2] + B[2] + C[2]) / 3;
                r->clut = (u16)((face ? other : c->clut) + ROW_CLUT);
                for (int j = 0; j < 3; j++) {
                    r->x[j] = p[e[j]][0];
                    r->y[j] = p[e[j]][1];
                    for (int k = 0; k < 3; k++) {             /* the first game's light: less dark under the figure */
                        int l = i >= 16 ? 150 : m->yaw < 0 ? 92 + (c->c[e[j]][k] >> 1) : 44 + (c->c[e[j]][k] * 3 >> 2);   /* (its back is darker) */
                        r->rgb[j][k] = (u8)(l > 255 ? 255 : l);
                    }
                    memcpy(r->uv[j], c->uv[e[j]], 2);
                    if (face && m->face == SHUT) r->uv[j][0] = (u8)(r->uv[j][0] + EYE_W);
                }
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
    if (m->k0 == LYING && m->k1 >= L_DIVE) off += 4 * k;       /* (slighter than the sprite: lower, with Tomba still on its back) */
    s->off = fresh ? off : s->off + (off - s->off) * 0.35f;
    s->shown = port_frame;

    /* the sprite's own turn: the same formula as its corners */
    float ang = (float)(*(const int *)(o + 0x8c) & 255) * 16, sn = port_t3d_sine(ang), cs = port_t3d_sine(ang + 1024);
    int sx = (short)xy, sy = xy >> 16, by = (int)(ang - s->ang) & 4095, spun = fresh || (by > 400 && by < 4096 - 400);
    s->ang = ang;
    for (int i = 0; i < count; i++)
        for (int j = 0; j < 3; j++) {
            float x = t[i].x[j], y = t[i].y[j] + s->off + (float)m->sink;
            t[i].x[j] = (float)sx + x * cs + y * sn;
            t[i].y[j] = (float)sy - x * sn + y * cs;
        }
    if (getenv("PORT_PIG_LOG")) port_printf("PIG %d: %p family %d flag %d frame %d at %d,%d size %d turn %d\n", port_frame, obj, fam, o[0x2e], fr, sx, sy, size, *(const int *)(o + 0x8c) & 255);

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
