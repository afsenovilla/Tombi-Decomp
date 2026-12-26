/* --tomba3d DISC (port only, off by default): Tombi! 2's 3D Tomba in place of the side view's sprite.

   DISC is the player's own Tombi! 2 disc (a raw .bin / .img, a 2048-byte .iso, or a folder with its extracted files:
   MAIN.EXE, CD/TOMBA2.IDX, .DAT, .IMG).  The model, its textures and its poses are read from it at start; nothing of
   it is in this repository.  The formats come from the Tombi! 2 decompilation (2tombi2decomp, src/main/main.c):
     - IDX sector 1 = the resident set: u32 IMG start, end, DAT start, end, n, n x (group << 24 | offset), and at word
       0x40 the DAT ranges of Tomba's models (one per outfit; the first is the green trousers);
     - model file: u32 (n << 16), n u32 offsets; a part: u16 triangles, u16 quads, 12 bytes, then 36-byte triangles
       (func_8007FDB0) and 44-byte quads (func_8008007C);
     - group 4 = the poses: u32 (flags << 24 | offset) each, 12-bit angles (func_80076904);
     - MAIN.EXE: the part tree (parent, x, y, z), the table of 239 animations (8-byte steps: pose, -, -, flags | ticks)
       and the face / hands each one uses (func_80054790).

   The game goes on as ever: its own sprite is worked out (and only not linked, port_tomba3d_hides), and its animation
   script says what Tomba is doing.  MAP below pairs each of the 90 scripts with poses of the second game; the scripts
   that move the player are followed by phase, so that feet, bites and swings keep the first game's timing.

   Drawing: one marker packet goes to the sprite's place in the ordering table.  When the list is drawn the marker
   calls port_tomba3d_list (shims/gpu.c port_t3d_draw): the 64 x 147 words of texture and palettes are swapped into
   VRAM, the triangles drawn far to near (they share the sprite's depth, as the sprite did), and VRAM put back. */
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
extern unsigned char *PLAYER_EXT;
extern int PLAYER_ANIM_TABLE[];

const char *port_tomba3d_path;

/* ------------------------------------------------------------------ the disc */
static u8 *slurp(FILE *f, long off, long n)
{
    u8 *b = malloc((size_t)n + 16);
    if (b && (fseek(f, off, SEEK_SET) || fread(b, 1, (size_t)n, f) != (size_t)n)) {
        free(b);
        b = 0;
    }
    return b;
}
static u32 rd32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }
static int rd16(const u8 *p) { return (int16_t)(p[0] | p[1] << 8); }

typedef struct { FILE *f; int raw; } Iso;
static u8 *iso_read(Iso *d, u32 lba, u32 size)
{
    u32 n = (size + 2047) / 2048;
    u8 *b;
    if (size > (64u << 20) || !(b = malloc((size_t)n * 2048 + 16))) return 0;
    for (u32 i = 0; i < n; i++) {
        long at = d->raw ? (long)(lba + i) * 2352 + 24 : (long)(lba + i) * 2048;
        if (fseek(d->f, at, SEEK_SET) || fread(b + (size_t)i * 2048, 1, 2048, d->f) != 2048) {
            free(b);
            return 0;
        }
    }
    return b;
}
/* the entry NAME of a directory; 1 when found */
static int iso_find(Iso *d, u32 lba, u32 size, const char *name, u32 *olba, u32 *osize)
{
    u8 *b = iso_read(d, lba, size);
    int ok = 0;
    size_t nl = strlen(name);
    if (!b) return 0;
    for (u32 o = 0; o + 33 < size && !ok; ) {
        const u8 *e = b + o;
        if (!e[0]) {
            o = (o / 2048 + 1) * 2048;
            continue;
        }
        if (o + e[0] > size) break;
        if (e[32] >= nl && 33 + nl <= e[0] && !memcmp(e + 33, name, nl) && (e[32] == nl || e[33 + nl] == ';')) {
            *olba = rd32(e + 2);
            *osize = rd32(e + 10);
            ok = 1;
        }
        o += e[0];
    }
    free(b);
    return ok;
}
static u8 *disc_file(const char *path, const char *dir, const char *name, u32 *size)
{
    char p[1200];
    FILE *f;
    u8 *b = 0;
    snprintf(p, sizeof p, dir ? "%s/%s/%s" : "%s/%s%s", path, dir ? dir : "", name);
    if ((f = fopen(p, "rb"))) {                       /* a folder */
        fseek(f, 0, SEEK_END);
        long n = ftell(f);
        b = slurp(f, 0, n);
        *size = (u32)n;
        fclose(f);
        return b;
    }
    Iso d = { fopen(path, "rb"), 1 };
    if (!d.f) return 0;
    for (d.raw = 1; d.raw >= 0 && !b; d.raw--) {
        u8 *v = iso_read(&d, 16, 2048);
        u32 lba, sz;
        if (v && !memcmp(v + 1, "CD001", 5)) {
            lba = rd32(v + 156 + 2);
            sz = rd32(v + 156 + 10);
            if ((!dir || iso_find(&d, lba, sz, dir, &lba, &sz)) && iso_find(&d, lba, sz, name, &lba, &sz)) {
                b = iso_read(&d, lba, sz);
                *size = sz;
            }
        }
        free(v);
    }
    fclose(d.f);
    return b;
}

/* ------------------------------------------------------------------ the model */
#define PARTS 17
#define MODELS 21
#define ANIMS 239
#define POSES 1200
typedef struct { short v[4][3]; u8 c[4][3], uv[4][2]; u16 clut; u8 n, plain; } Face;   /* plain: not shaded */
typedef struct { Face *f; int n; } Mesh;
/* rot: quaternions (w, x, y, z).  Between two poses the three angles cannot be blended one by one: the same turn is
   written with other angles in the next pose (x + 180, 180 - y, z + 180) and the part would spin on the way */
typedef struct { float root[3], rot[PARTS][4], scale[PARTS][3]; } Pose;
static void turned(float *q, const float *r);
static float sine(float a);
typedef struct { short pose, ticks; } Step;
static Mesh mesh[MODELS];
static short tree[PARTS][4];
static Pose *poses;
static int pose_n;
static struct { Step s[64]; int n, loop; } anim[ANIMS];
static u8 look[ANIMS][3];
static u16 tex[PORT_T3D_H][PORT_T3D_W];
static u16 cluts[11];
static int clut_n, state;      /* state: 0 not tried, 1 ready, -1 no */

#define TEX_ROWS 72
#define EYES (TEX_ROWS + 16)       /* the first game's eye, drawn here at twice the detail: 48 rows */
#define CLUTS (EYES + 48)          /* then a row for each palette */
#define SHADE 116               /* what is kept of the model's painted light, of 128, and what is added to it */
#define LIGHT 14

static int clut_row(u16 id)
{
    for (int i = 0; i < clut_n; i++) if (cluts[i] == id) return i;
    if (clut_n == 11) return -1;
    cluts[clut_n] = id;
    return clut_n++;
}

static int load_meshes(const u8 *m, u32 size)
{
    if (size < 4 + 4 * MODELS || rd32(m) >> 16 != MODELS) return 0;
    for (int i = 0; i < MODELS; i++) {
        u32 o = rd32(m + 4 + 4 * i);
        if (o + 16 > size) return 0;
        int nt = (u16)rd16(m + o), nq = (u16)rd16(m + o + 2);
        const u8 *p = m + o + 16;
        if (nt + nq > 400 || p + nt * 36 + nq * 44 > m + size) return 0;
        Face *f = mesh[i].f = calloc((size_t)(nt + nq), sizeof *f);
        mesh[i].n = nt + nq;
        for (int k = 0; k < nt + nq; k++, f++) {
            int q = k >= nt;
            static const u8 at3[3][3] = { { 16, 18, 20 }, { 24, 26, 22 }, { 28, 30, 32 } };
            static const u8 at4[4][3] = { { 20, 22, 24 }, { 28, 30, 26 }, { 32, 34, 36 }, { 40, 42, 38 } };
            u32 c0 = rd32(p), c1 = rd32(p + 4);
            u32 c[4] = { q ? c0 & 0xF0F0F0 : c0, q ? c0 << 4 & 0xF0F0F0 : c1 & 0xF0F0F0,
                         q ? c1 & 0xF0F0F0 : c1 << 4 & 0xF0F0F0, c1 << 4 & 0xF0F0F0 };
            const u8 *t[4] = { p + 8, p + 12, q ? p + 16 : p + 34, p + 18 };
            f->n = q ? 4 : 3;
            int row = clut_row((u16)rd16(p + 10));
            if (row < 0) return 0;
            f->clut = (u16)row;
            for (int j = 0; j < f->n; j++) {
                for (int a = 0; a < 3; a++) {
                    f->v[j][a] = (short)rd16(p + (q ? at4[j][a] : at3[j][a]));
                    f->c[j][a] = (u8)(c[j] >> 8 * a);
                }
                f->uv[j][0] = t[j][0];
                /* the page's rows used: 0..71, and 136..151 (the armlet), which go right under them */
                f->uv[j][1] = t[j][1] >= 136 ? t[j][1] - 136 + TEX_ROWS : t[j][1];
            }
            p += q ? 44 : 36;
        }
    }
    return 1;
}

static int load_poses(const u8 *b, u32 size)
{
    pose_n = 0;
    poses = calloc(POSES, sizeof *poses);
    for (int k = 0; k < POSES && 4 * (u32)k + 4 < size; k++) {
        u32 w = rd32(b + 4 * k), o = w & 0xFFFFFF, fl = w >> 24, nib = 0;
        int n = fl & 0x3F;
        Pose *p = &poses[k];
        if (n < PARTS || n > 19 || o + (n * (fl & 0x40 ? 9 : 5) + 10) > size) break;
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
            float r[3];
            for (int a = 0; a < 3; a++) r[a] = (float)TWELVE();
            turned(p->rot[i], r);
            for (int a = 0; a < 3; a++) p->scale[i][a] = fl & 0x40 ? (float)TWELVE() / 512.0f : 1.0f;
        }
        pose_n = k + 1;
    }
    return pose_n > 1100;
}

static int load_exe(const u8 *x, u32 size)
{
    static const short TREE0[8] = { -1, -10, 23, 0, 0, 5, -51, 0 };
    u32 lay = 0, tab = 0;
#define VA(o) ((o) - 0x800u + 0x80010000u)
#define OFF(a) ((a) - 0x80010000u + 0x800u)
    for (u32 o = 0x800; o + 0x1000 < size; o += 4) {
        /* the animation table: 239 pointers right before the first animation's steps */
        if (!tab && rd32(x + o) == VA(o) + ANIMS * 4 && rd32(x + o + 4) == VA(o) + ANIMS * 4 + 8) tab = o;
        if (!lay) {
            int k = 0;
            while (k < 8 && rd16(x + o + 2 * (u32)k) == TREE0[k]) k++;
            if (k == 8) lay = o;
        }
    }
    if (!lay || !tab) return 0;
    for (int i = 0; i < PARTS; i++) for (int a = 0; a < 4; a++) tree[i][a] = (short)rd16(x + lay + 8 * i + 2 * a);
    for (int i = 0; i < PARTS; i++) if (tree[i][0] >= i) return 0;
    for (int i = 0; i < ANIMS; i++) {
        u32 a = OFF(rd32(x + tab + 4 * i)), a0 = a;
        int k = x[lay + 0x350 + i];                    /* the face and hands: a row of three part numbers */
        memcpy(look[i], x + lay + 0x504 + 3 * (k < 9 ? k : 0), 3);
        for (int j = 0; j < 3; j++) if (look[i][j] >= MODELS) return 0;
        anim[i].loop = -1;
        while (anim[i].n < 64 && a + 12 < size) {
            int fl = rd16(x + a + 6);
            Step *s = &anim[i].s[anim[i].n++];
            s->pose = (short)rd16(x + a);
            s->ticks = (short)(fl & 0xFFF);
            if (fl & 0x4000) {
                u32 to = OFF(rd32(x + a + 8));
                if (to >= a0 && to <= a) anim[i].loop = (int)(to - a0) / 8;
                break;
            }
            if (fl & 0x8000) break;
            a += 8;
        }
    }
    return 1;
}

/* the resident images: u32 n, n x (x, y, w, h, u32 packed size), the packed data at 0x800 (f_DecompressPackedAreaImage) */
static int load_texture(const u8 *b, u32 size)
{
    static const int back[8][2] = { { 0, 0 }, { -1, 0 }, { 0, -1 }, { -1, -1 }, { -2, -1 }, { -3, -1 }, { 1, -1 }, { 2, -1 } };
    static u16 v[512][1024];
    u32 at = 0x800;
    memset(v, 0, sizeof v);
    for (u32 i = 0; i < rd32(b) && i < 160; i++) {
        const u8 *r = b + 4 + 12 * i;
        int x = rd16(r), y = rd16(r + 2), w = rd16(r + 4), h = rd16(r + 6);
        u32 end = at + rd32(r + 8), max = (u32)w * (u32)h * 2, n = 0;
        if (x < 0 || y < 0 || w <= 0 || h <= 0 || x + w > 1024 || y + h > 512 || end > size) return 0;
        u8 *o = calloc(max + 32, 1);
        for (u32 s = at; s < end; ) {
            int c = b[s++], len = c >> 3, k = c & 7;
            long d = k ? back[k][0] + (long)back[k][1] * w * 2 : 0;
            if (!k && !len) break;
            for (; len; len--) {
                u8 q = k ? ((long)n + d >= 0 ? o[(long)n + d] : 0) : s < end ? b[s++] : 0;
                if (n < max) o[n++] = q;
            }
        }
        for (int j = 0; j < h; j++) memcpy(&v[y + j][x], o + j * w * 2, (size_t)w * 2);
        free(o);
        at = end;
    }
    /* page 0x17 = VRAM (448, 256) */
    for (int j = 0; j < TEX_ROWS + 16; j++) memcpy(tex[j], &v[256 + (j < TEX_ROWS ? j : j - TEX_ROWS + 136)][448], 128);
    for (int i = 0; i < clut_n; i++) memcpy(tex[CLUTS + i], &v[cluts[i] >> 6 & 511][(cluts[i] & 63) * 16], 32);
    return 1;
}

/* ------------------------------------------------------------------ the first game's look */
/* its sprite's colours, dark to light (measured on the screen) */
static const u8 HAIR[5][3] = { { 74, 16, 57 }, { 115, 24, 90 }, { 172, 57, 131 }, { 213, 82, 164 }, { 246, 148, 222 } },
                SKIN[5][3] = { { 131, 65, 41 }, { 172, 98, 57 }, { 213, 148, 82 }, { 238, 180, 106 }, { 255, 222, 164 } },
                CLOTH[5][3] = { { 8, 57, 0 }, { 8, 98, 0 }, { 24, 131, 0 }, { 49, 156, 0 }, { 65, 205, 0 } };

static u16 recolour(u16 p, int cloth)
{
    int r = (p & 31) << 3, g = (p >> 5 & 31) << 3, b = (p >> 10 & 31) << 3, y = (r * 77 + g * 150 + b * 29) >> 8;
    int hi = r > g ? r : g, lo = r < g ? r : g, at;
    const u8 (*k)[3];
    if (b > hi) hi = b;
    if (b < lo) lo = b;
    if (hi - lo < 24 && !cloth) return p;                       /* greys: the teeth */
    if (cloth && g <= r + 8) k = CLOTH, at = y * 3;             /* the shorts' torn white seams: the sprite's are plain */
    else if (g > r) k = CLOTH, at = (g - 72) * 4 * 256 / 80;
    else if (b >= g) k = HAIR, at = (y - 40) * 4 * 256 / 125;
    else k = SKIN, at = (y - 40) * 4 * 256 / 190;
    at = at < 0 ? 0 : at > 1023 ? 1023 : at;
    u16 o = p & 0x8000;
    for (int a = 0; a < 3; a++) {
        int c = k[at >> 8][a] + (((k[(at >> 8) + 1][a] - k[at >> 8][a]) * (at & 255)) >> 8);
        o |= (u16)((c >> 3) << 5 * a);
    }
    return o;
}

/* the face of the first game's, drawn after its sprites.  As a rule he has no mouth at all; it opens (the second
   game's open head) when he shouts, cheers or is hurt, and is a small hole when he is cold or tired */
enum { LIDDED, WIDE, HALF };    /* eyes: under a heavy lid / popping out / half shut */
enum { NONE, SMALL, OPEN };     /* the mouth */
static void face_of(int script, int *eyes, int *mouth)
{
    static const u8 ODD[][3] = {
        { 30, WIDE, OPEN }, { 34, LIDDED, OPEN }, { 40, LIDDED, OPEN }, { 41, HALF, SMALL }, { 46, WIDE, OPEN }, { 57, WIDE, OPEN },
        { 58, WIDE, OPEN }, { 59, WIDE, OPEN },   { 60, WIDE, NONE },   { 65, HALF, SMALL }, { 75, LIDDED, SMALL }, { 77, WIDE, OPEN },
        { 78, LIDDED, OPEN }, { 80, LIDDED, OPEN }, { 81, HALF, SMALL }, { 82, HALF, SMALL }, { 83, WIDE, OPEN }, { 84, WIDE, OPEN },
        { 85, WIDE, OPEN }, { 86, WIDE, NONE }
    };
    *eyes = LIDDED;
    *mouth = NONE;
    for (unsigned i = 0; i < sizeof ODD / sizeof ODD[0]; i++)
        if (ODD[i][0] == script) {
            *eyes = ODD[i][1];
            *mouth = ODD[i][2];
        }
}

static u16 rgb15(const u8 *c) { return (u16)(c[0] >> 3 | c[1] >> 3 << 5 | c[2] >> 3 << 10); }
static void dot(int u, int v, int c)
{
    u8 *q = &((u8 *)tex)[v * 128 + u / 2];
    *q = (u8)(u & 1 ? (*q & 15) | c << 4 : (*q & 240) | c);
}
/* under the texture, at twice its detail: three eyes, 32 texels apart (column 0 = the nose's side), and two muzzles */
#define EYE_STEP 32
#define MUZZLE 100
#define MUZZLE_STEP 64
static int eye_row = -1, skin_row = -1;
static void draw_face(void)
{
    static const u8 black[3] = { 16, 8, 16 }, white[3] = { 255, 255, 255 };
    u16 *k = tex[CLUTS + eye_row], *f = tex[CLUTS + skin_row];
    k[0] = rgb15(black);
    k[1] = rgb15(white);
    k[2] = f[14];
    k[3] = f[12];
    f[0] = k[0];
    for (int kind = LIDDED; kind <= HALF; kind++)
        for (int v = 0; v < 48; v++)
            for (int u = 0; u < 28; u++) {
                float x = ((float)u - 13.5f) / 13.5f, y = ((float)v - 24) / 15.5f, a = ((float)u - 8.5f) / 3.3f, b = ((float)v - 25) / 3.4f;
                float in = x * x + y * y, cut = kind == LIDDED ? -0.70f : kind == HALF ? -0.05f : -2;
                int c = in >= 1 ? 2 : y < cut - 0.32f && kind == HALF ? 2 : y < cut && (u > 3 || kind == HALF) ? 0 : 1;
                if (kind == LIDDED && in >= 1 && in < 1.3f && y < -0.45f && u > 5) c = 0;   /* (two lids, not a frown) */
                if (c == 1 && a * a + b * b < 1) c = 0;
                dot(u + EYE_STEP * kind, EYES + v, c);
            }
    for (int v = 0; v < 32; v++)
        for (int u = 0; u < 62; u++)
            for (int small = 0; small < 2; small++) {
                float x = ((float)u - 30) / 5.5f, y = ((float)v - 26) / 3.2f;
                int nose = v >= 20 && v <= 21 && u >= 28 && u <= 32;    /* (the shadow under it) */
                dot(MUZZLE + MUZZLE_STEP * small + u, EYES + v, small && x * x + y * y < 1 ? 0 : nose ? 10 : 14);
            }
    for (int v = 0; v < 16; v++) for (int u = 16; u < 47; u++) dot(u, v, 14);   /* the open head's: no scratches */
    /* the open mouth: black, a row of teeth above, a dark tongue */
    int m = clut_row(0x78DF);
    static const u8 tongue[3] = { 131, 32, 24 };
    if (m >= 0) {
        for (int v = 32; v < 48; v++)
            for (int u = 172; u < 200; u++) {
                float x = ((float)u - 186.5f) / 5.5f, y = ((float)v - 47) / 4.5f;
                dot(u, v, v <= 33 ? 1 : x * x + y * y < 1 ? 2 : 0);
            }
        tex[CLUTS + m][0] = k[0];
        tex[CLUTS + m][1] = k[1];
        tex[CLUTS + m][2] = rgb15(tongue);
        for (int n = 0; n < mesh[18].n; n++)
            if (mesh[18].f[n].clut == (u16)m) mesh[18].f[n].plain = 1;
    }
    for (int h = 1; h <= 18; h += h == 1 ? 16 : 1)
        for (int n = 0; n < mesh[h].n; n++) {
            Face *q = &mesh[h].f[n];
            for (int j = 0; j < q->n; j++) {
                u8 *t = q->uv[j];
                if (q->clut == eye_row) {
                    q->plain = 1;
                              /* by its place, so that the eye is as round on every head */
                    t[0] = (u8)(t[0] * 2);
                    t[1] = (u8)(EYES + 24 + (q->v[j][1] + 44));
                } else if (q->clut == skin_row && h == 1) {
                    t[0] = (u8)(MUZZLE + (t[0] - 16) * 2);
                    t[1] = (u8)(EYES + t[1] * 2);
                }
            }
        }
}

/* the second game's Tomba made to look like the first's: no armlet, his colours, his eyes */
static void restyle(void)
{
    eye_row = clut_row(0x685F);
    skin_row = clut_row(0x689F);
    /* the forearm with the armlet (part 6): the other one's (3), mirrored */
    if (mesh[6].n >= mesh[3].n) {
        mesh[6].n = mesh[3].n;
        for (int i = 0; i < mesh[3].n; i++) {
            const Face *a = &mesh[3].f[i];
            Face *b = &mesh[6].f[i];
            *b = *a;
            for (int j = 0; j < a->n; j++) {
                int k = j < 2 ? 1 - j : a->n == 4 ? 5 - j : j;
                memcpy(b->v[j], a->v[k], sizeof b->v[j]);
                memcpy(b->c[j], a->c[k], sizeof b->c[j]);
                memcpy(b->uv[j], a->uv[k], sizeof b->uv[j]);
                b->v[j][2] = (short)-b->v[j][2];
            }
        }
    }
    /* the hair: the locks at the sides higher and further out, off the ears and the neck (three heads: 1, 17, 18) */
    static const int HEADS[3] = { 1, 17, 18 };
    for (int h = 0; h < 3; h++)
        for (int f = 0; f < mesh[HEADS[h]].n; f++)
            for (int j = 0; j < 4; j++) {
                short *v = mesh[HEADS[h]].f[f].v[j];
                int z = v[2] < 0 ? -v[2] : v[2];
                if (v[0] > 25 && v[1] > -60 && v[1] < -44 && z < 32 && mesh[HEADS[h]].f[f].clut != clut_row(0x685F)) v[1] -= 6;   /* the fringe, off the eyes */
                if (z < 38 || v[0] > -15) continue;
                v[1] = (short)(v[1] - (v[1] > -45 ? 26 : 8));
                v[2] = (short)(v[2] * 9 / 8);
            }
    /* the hands: plain, without the lines drawn on them (a texel of the forearm's) */
    static const u8 HANDS[4] = { 4, 7, 19, 20 };
    for (int i = 0; i < 4; i++)
        for (int f = 0; f < mesh[HANDS[i]].n; f++)
            for (int j = 0; j < 4; j++) {
                mesh[HANDS[i]].f[f].uv[j][0] = 40;
                mesh[HANDS[i]].f[f].uv[j][1] = 68;
            }
    for (int i = 0; i < clut_n; i++)
        if (cluts[i] != 0x78DF)                                 /* (the open mouth) */
            for (int k = 0; k < 16; k++) tex[CLUTS + i][k] = recolour(tex[CLUTS + i][k], cluts[i] == 0x795F);
    if (eye_row >= 0 && skin_row >= 0) draw_face();
    /* its painted shading is much stronger than the sprite's */
    for (int i = 0; i < MODELS; i++)
        for (int f = 0; f < mesh[i].n; f++)
            for (int j = 0; j < 4; j++)
                for (int a = 0; a < 3; a++) mesh[i].f[f].c[j][a] = mesh[i].f[f].plain ? 128 : (u8)(LIGHT + mesh[i].f[f].c[j][a] * SHADE / 128);
}

/* how much bigger each part is than the second game's, along its own axes: the head, the forearms, the fists, the feet */
static const float FAT[PARTS][3] = {
    [0] = { 1.05f, 1, 1.14f }, [1] = { 1.08f, 1.03f, 1.08f }, [2] = { 1.12f, 1.12f, 1.16f }, [3] = { 1.2f, 1.2f, 1 }, [4] = { 1.2f, 1.25f, 1.1f },
    [5] = { 1.12f, 1.12f, 1.16f }, [6] = { 1.2f, 1.2f, 1 }, [7] = { 1.2f, 1.25f, 1.1f }, [8] = { 1.05f, 1, 1.12f },
    [9] = { 1.14f, 1.12f, 1.16f }, [10] = { 1.1f, 1, 1.1f }, [11] = { 1.15f, 1, 1.15f },
    [12] = { 1.14f, 1.12f, 1.16f }, [13] = { 1.1f, 1, 1.1f }, [14] = { 1.15f, 1, 1.15f }, [15] = { 1, 1, 1 }, [16] = { 1, 1, 1 }
};

static int load(void)
{
    u32 xs = 0, is = 0, ds = 0, gs = 0, ok = 0;
    u8 *x = disc_file(port_tomba3d_path, 0, "MAIN.EXE", &xs), *ix = disc_file(port_tomba3d_path, "CD", "TOMBA2.IDX", &is),
       *d = disc_file(port_tomba3d_path, "CD", "TOMBA2.DAT", &ds), *g = disc_file(port_tomba3d_path, "CD", "TOMBA2.IMG", &gs);
    if (x && ix && d && g && is >= 4096) {
        const u8 *w = ix + 2048;
        u32 dat = rd32(w + 8), n = rd32(w + 16), p4 = 0, p5 = 0, m0 = rd32(w + 0x100), m1 = rd32(w + 0x104);
        for (u32 i = 0; i < n && i < 58; i++) {
            u32 e = rd32(w + 20 + 4 * i);
            if (e >> 24 == 4) p4 = dat + (e & 0xFFFFFF);
            if (e >> 24 == 5) p5 = dat + (e & 0xFFFFFF);
        }
        ok = m0 < m1 && m1 <= ds && p4 && p4 < p5 && p5 <= ds && rd32(w) < rd32(w + 4) && rd32(w + 4) <= gs
             && load_exe(x, xs) && load_meshes(d + m0, m1 - m0) && load_poses(d + p4, p5 - p4)
             && load_texture(g + rd32(w), rd32(w + 4) - rd32(w));
    }
    if (ok) restyle();
    free(x);
    free(ix);
    free(d);
    free(g);
    port_printf(ok ? "[port2] tomba3d: Tombi! 2's model read from %s (%d poses, %d palettes)\n"
                   : "[port2] tomba3d: %s is not a Tombi! 2 disc this can read; the sprite stays\n",
                port_tomba3d_path, pose_n, clut_n);
    return ok ? 1 : -1;
}

/* ------------------------------------------------------------------ which poses for which script */
enum { FREE, SLOW, PHASE, PINGPONG }; /* played at its own speed / at a third of it / following the script / there and back
                                         in each round of it */
enum { FEET, TOP, MID };        /* what is lined up with the sprite: the ground, its top, its middle */
/* yaw: 0 = side on, 1024 = to the screen, -1024 = into it.  k0..k1: poses (either way round) */
typedef struct { u8 id, anim, mode, place; short k0, k1, yaw, yaw1; } Map;
#define SAME 9999
static const Map MAP[] = {
#include "tomba3d_map.inc"
};
#define MAPS (int)(sizeof MAP / sizeof MAP[0])

typedef struct { short pose, box, arg; u16 dur; } T1Step;
/* the id (0..89) of the script o->anim points into, the step's number and count, the ticks before it and in all.  A
   long last step (a held pose) counts as 6 ticks */
static int script_at(const char *at, int *loop, float *phase, int timer)
{
    int best = -1, bs = 0;
    const char *bp = 0;
    for (int i = 0; i < 90; i++) {
        const char *s = (const char *)(uintptr_t)(u32)PLAYER_ANIM_TABLE[i];
        if (!s || at < s || at >= s + 8 * 24 || (at - s) & 7 || (bp && s <= bp)) continue;
        for (int n = 0; n < 24; n++) {
            const T1Step *e = (const T1Step *)(s + 8 * n);
            if ((const char *)e == at) {
                best = i;
                bp = s;
                bs = n;
                break;
            }
            if (e->dur & 0xC000) break;
        }
    }
    if (best < 0) return -1;
    float before = 0, all = 0;
    for (int n = 0; n < 24; n++) {
        const T1Step *e = (const T1Step *)(bp + 8 * n);
        int d = e->dur & 0x3FFF, c = d > 12 ? 6 : d;
        if (n < bs) before += (float)c;
        if (n == bs) {
            int gone = d - timer;
            before += (float)(gone < 0 ? 0 : gone > c ? c : gone);
        }
        all += (float)c;
        if (e->dur & 0xC000) {
            *loop = (e->dur & 0x4000) != 0;
            break;
        }
    }
    *phase = all > 0 ? before / all : 0;
    return best;
}

static void mix(Pose *o, const Pose *a, const Pose *b, float t)
{
    Pose r;
    for (int k = 0; k < 3; k++) r.root[k] = a->root[k] + (b->root[k] - a->root[k]) * t;
    for (int i = 0; i < PARTS; i++)
        {
            const float *p = a->rot[i], *q = b->rot[i];
            float same = p[0] * q[0] + p[1] * q[1] + p[2] * q[2] + p[3] * q[3], n = 0, k1 = same < 0 ? -t : t;
            for (int k = 0; k < 4; k++) {
                r.rot[i][k] = p[k] * (1 - t) + q[k] * k1;
                n += r.rot[i][k] * r.rot[i][k];
            }
            float u = 1.5f - 0.5f * n;                          /* 1 / its length (0.7 to 1), by Newton: no libm */
            for (int k = 0; k < 4; k++) u *= 1.5f - 0.5f * n * u * u;
            for (int k = 0; k < 4; k++) r.rot[i][k] *= u;
            for (int k = 0; k < 3; k++) r.scale[i][k] = a->scale[i][k] + (b->scale[i][k] - a->scale[i][k]) * t;
        }
    *o = r;
}
static const Pose *pose_at(int k) { return &poses[k < 0 || k >= pose_n ? 14 : k]; }

/* ------------------------------------------------------------------ one frame */
typedef float M3[3][3];
static void mul(M3 o, M3 a, M3 b)
{
    M3 r;
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) r[i][j] = a[i][0] * b[0][j] + a[i][1] * b[1][j] + a[i][2] * b[2][j];
    memcpy(o, r, sizeof r);
}
/* the sine of an angle of 4096 to the turn; the port links no libm: a table, filled by turning a vector */
static int whole(float a)                           /* floor */
{
    int i = (int)a;
    return (float)i > a ? i - 1 : i;
}
static float sine(float a)
{
    static float tab[4097];
    if (tab[1024] == 0) {
        const double c = 0.99999882345170190, s = 0.00153398018628476561;   /* of one step */
        double x = 1, y = 0;
        for (int i = 0; i <= 4096; i++) {
            double n = x * c - y * s;
            tab[i] = (float)y;
            y = y * c + x * s;
            x = n;
        }
    }
    int i = whole(a);
    float f = a - (float)i;
    i &= 4095;
    return tab[i] + (tab[i + 1] - tab[i]) * f;
}
static void euler(M3 o, const float *r)            /* RotMatrix: X * Y * Z, 4096 = a turn */
{
    float a = sine(r[0]), A = sine(r[0] + 1024), b = sine(r[1]), B = sine(r[1] + 1024), c = sine(r[2]), C = sine(r[2] + 1024);
    M3 x = { { 1, 0, 0 }, { 0, A, -a }, { 0, a, A } }, y = { { B, 0, b }, { 0, 1, 0 }, { -b, 0, B } },
       z = { { C, -c, 0 }, { c, C, 0 }, { 0, 0, 1 } };
    mul(o, x, y);
    mul(o, o, z);
}

/* the same turn as a quaternion, and a quaternion's matrix */
static void turned(float *q, const float *r)
{
    float a = sine(r[0] / 2), A = sine(r[0] / 2 + 1024), b = sine(r[1] / 2), B = sine(r[1] / 2 + 1024),
          c = sine(r[2] / 2), C = sine(r[2] / 2 + 1024);
    float w = A * B, x = a * B, y = A * b, z = a * b;           /* X * Y */
    q[0] = w * C - z * c;
    q[1] = x * C + y * c;
    q[2] = y * C - x * c;
    q[3] = z * C + w * c;
}
static void matrix(M3 o, const float *q)
{
    float w = q[0], x = q[1], y = q[2], z = q[3];
    M3 r = { { 1 - 2 * (y * y + z * z), 2 * (x * y - w * z), 2 * (x * z + w * y) },
             { 2 * (x * y + w * z), 1 - 2 * (x * x + z * z), 2 * (y * z - w * x) },
             { 2 * (x * z - w * y), 2 * (y * z + w * x), 1 - 2 * (x * x + y * y) } };
    memcpy(o, r, sizeof r);
}

#define LISTS 4                 /* (the game builds a list while the one before is drawn) */
#define SCALE 0.168f            /* pixels per unit of the second game's: the sprite's size */
#define PONYTAIL 15             /* parts 15 and 16, the last ones: left out, the first game's Tomba has none (the user) */
#define GROUND 142.0f           /* the feet under the model's origin */
#define FAR_AWAY 1500.0f        /* the eye's distance, for a little perspective within the figure */
static PortT3dTri tris[LISTS][PORT_T3D_TRIS];
static int tri_n[LISTS];
static int turn;

static struct {
    int id, step, loop, shown;
    const char *at;
    float tick, ph, blend, yaw, off;
    Pose from, now;
    unsigned frame;
} st = { .id = -1 };

static int nearer(const void *a, const void *b)
{
    float d = ((const PortT3dTri *)b)->z - ((const PortT3dTri *)a)->z;
    return d < 0 ? -1 : d > 0;
}

const PortT3dTri *port_tomba3d_list(unsigned i, int *n, const unsigned short **t)
{
    if (i >= LISTS) return 0;
    *n = tri_n[i];
    *t = &tex[0][0];
    return tris[i];
}

int port_tomba3d_hides(void)
{
    if (!port_tomba3d_path) return 0;
    if (!state) state = load();
    return state > 0;
}

/* research: PORT_T3D_SHOW=FRAME starts script n of the table at FRAME + 48 n, with and without --tomba3d, to compare the
   sprite and the model pose by pose (the player must be standing still) */
static void show_all(u8 *o)
{
    static int from = -1;
    if (from < 0) from = getenv("PORT_T3D_SHOW") ? atoi(getenv("PORT_T3D_SHOW")) : 0;
    int n = (port_frame - from) / 48;
    if (!from || port_frame < from || n > 89 || (port_frame - from) % 48) return;
    const u8 *s = (const u8 *)PLAYER_ANIM_TABLE[n];
    *(const u8 **)(o + 0x24) = s;
    *(short *)(o + 0x2c) = (short)(rd16(s + 6) & 0x3fff);
}

/* the end of drawPlayerSpriteDefault: (sx, sy) = the player's place on the screen, z = its ordering table depth */
void port_tomba3d_draw(void *obj, int sx, int sy, int z)
{
    const u8 *o = obj;
    const Map *m = 0;
    int loop = 0, id;
    float ph = 0;
    show_all(obj);
    if (!port_tomba3d_hides()) return;
    id = script_at(*(const char *const *)(o + 0x24), &loop, &ph, *(const short *)(o + 0x2c));
    if (id < 0 && st.id >= 0 && st.shown) {     /* (the frame a script is changed on points between two) */
        id = st.id;
        ph = st.ph;
        loop = st.loop;
    }
    /* at a script's end its last step's ticks start again and again while the sprite stays as it is: so does the model */
    const char *at0 = *(const char *const *)(o + 0x24);
    if (!loop && id == st.id && at0 == st.at && ph < st.ph) ph = st.ph;
    st.at = at0;
    st.ph = ph;
    st.loop = loop;
    for (int i = 0; i < MAPS; i++) if (MAP[i].id == id) m = &MAP[i];
    if (!m) m = &MAP[0];
    int left = (o[0x9d] ? PLAYER_EXT[7] : o[0x2e]) & 1;
    unsigned gap = (unsigned)port_frame - st.frame;
    st.frame = (unsigned)port_frame;

    /* the pose */
    Pose want;
    if (id != st.id) {
        st.from = st.now;
        st.blend = st.id < 0 || gap > 10 ? 1 : 0;
        st.id = id;
        st.step = 0;
        st.tick = 0;
        if (getenv("PORT_T3D_LOG")) port_printf("T3D %d: script %d (%d ticks) at %d,%d\n", port_frame, id, loop, sx, sy);
    }
    if (m->mode <= SLOW) {
        int n = anim[m->anim].n, next = st.step + 1;
        if (next >= n) next = anim[m->anim].loop >= 0 ? anim[m->anim].loop : n - 1;
        const Step *a = &anim[m->anim].s[st.step], *b = &anim[m->anim].s[next];
        float d = a->ticks > 0 ? (float)a->ticks : 1;
        mix(&want, pose_at(a->pose), pose_at(b->pose), st.tick / d);
        st.tick += m->mode == SLOW ? 0.2f : 0.6f;                               /* its 30 ticks a second to this game's 50 */
        if (st.tick >= d) {
            st.tick -= d;
            st.step = next;
        }
    } else {
        int dir = m->k1 < m->k0 ? -1 : 1, n = (m->k1 - m->k0) * dir + 1;
        int round = loop && m->mode == PHASE;
        float at = m->mode == PINGPONG ? (ph < 0.5f ? ph : 1 - ph) * 2 * (float)(n - 1) : ph * (float)(round ? n : n - 1);
        int a = (int)at, b = round ? (a + 1) % n : a + 1 < n ? a + 1 : n - 1;
        if (a > n - 1) a = n - 1;
        mix(&want, pose_at(m->k0 + dir * a), pose_at(m->k0 + dir * b), at - (float)a);
    }
    if (st.blend < 1) {
        st.blend += 0.2f;
        if (st.blend > 1) st.blend = 1;
        mix(&want, &st.from, &want, st.blend);
    }
    st.now = want;

    /* the way it faces; a turn goes past the screen side */
    float yaw = m->yaw1 == SAME ? m->yaw : m->yaw + (m->yaw1 - m->yaw) * ph;
    if (left) yaw = 2048 - yaw;
    if (!st.shown || gap > 10) st.yaw = yaw;
    if (yaw - st.yaw > 2100) st.yaw += 4096;
    if (yaw - st.yaw < -2100) st.yaw -= 4096;
    st.yaw += (yaw - st.yaw) * 0.3f;

    /* the parts */
    M3 rot[PARTS], base;
    float pos[PARTS][3], turnv[3] = { 0, st.yaw, 0 };
    euler(base, turnv);
    for (int i = 0; i < PARTS; i++) {
        int up = tree[i][0];
        M3 r;
        matrix(r, want.rot[i]);
        for (int a = 0; a < 3; a++) for (int k = 0; k < 3; k++) r[a][k] *= want.scale[i][k];
        mul(rot[i], up < 0 ? base : rot[up], r);
        for (int a = 0; a < 3; a++) {
            const float *q = up < 0 ? base[a] : rot[up][a];
            float r0 = up < 0 ? base[a][0] * want.root[0] + base[a][1] * want.root[1] + base[a][2] * want.root[2] : pos[up][a];
            pos[i][a] = q[0] * tree[i][1] + q[1] * tree[i][2] + q[2] * tree[i][3] + r0;
        }
    }
    static const u8 BURNT[3] = { 78, 60, 58 };     /* (the sprite's burnt frames are brown) */
    int burnt = id >= 83 && id <= 89;
    PortT3dTri *t = tris[turn];
    int eyes, mouth;
    face_of(id, &eyes, &mouth);
    int n = 0;
    float top = 1e9f, bottom = -1e9f;
    for (int i = 0; i < PONYTAIL; i++) {
        const u8 *lk = look[m->anim];
        const Mesh *g = &mesh[i == 1 ? (mouth == OPEN ? 18 : 1) : i == 4 ? lk[1] : i == 7 ? lk[2] : i];
        for (int f = 0; f < g->n; f++) {
            const Face *s = &g->f[f];
            float p[4][3];
            for (int j = 0; j < s->n; j++) {
                for (int a = 0; a < 3; a++)
                    p[j][a] = rot[i][a][0] * s->v[j][0] * FAT[i][0] + rot[i][a][1] * s->v[j][1] * FAT[i][1]
                              + rot[i][a][2] * s->v[j][2] * FAT[i][2] + pos[i][a];
                float k = SCALE * FAR_AWAY / (FAR_AWAY + p[j][2]);
                p[j][0] *= k;
                p[j][1] *= k;
                if (p[j][1] < top) top = p[j][1];
                if (p[j][1] > bottom) bottom = p[j][1];
            }
            for (int h = 0; h < s->n - 2 && n < PORT_T3D_TRIS; h++) {
                static const u8 half[2][3] = { { 0, 1, 2 }, { 1, 3, 2 } };
                const u8 *q = half[h];
                float *a = p[q[0]], *b = p[q[1]], *c = p[q[2]];
                if ((b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]) <= 0) continue;
                t[n].z = (a[2] + b[2] + c[2]) / 3;
                t[n].clut = s->clut + CLUTS;
                for (int j = 0; j < 3; j++) {
                    t[n].x[j] = p[q[j]][0];
                    t[n].y[j] = p[q[j]][1];
                    for (int a = 0; a < 3; a++) t[n].rgb[j][a] = burnt ? (u8)(s->c[q[j]][a] * BURNT[a] >> 7) : s->c[q[j]][a];
                    memcpy(t[n].uv[j], s->uv[q[j]], 2);
                    if (i == 1 && s->clut == eye_row) t[n].uv[j][0] += (u8)(EYE_STEP * eyes);
                    if (i == 1 && s->clut == skin_row && mouth == SMALL) t[n].uv[j][0] += MUZZLE_STEP;
                }
                n++;
            }
        }
    }
    qsort(t, (size_t)n, sizeof *t, nearer);
    tri_n[turn] = n;

    /* up or down: with the sprite's feet, top or middle (its frame's parts: dx, dy at 14 / 15, size at 10 / 11) */
    const u8 *tab = *(const u8 *const *)(o + 0x3c);
    int fr = **(const short *const *)(o + 0x24), hi = 127, lo = -128;
    for (int i = 0, c = rd16(tab + 4 * fr), at = (u16)rd16(tab + 4 * fr + 2); i < c && i < 8; i++) {
        const u8 *q = tab + at + 16 * i;
        int y0 = (signed char)q[15], y1 = y0 + q[11];
        if (y0 < hi) hi = y0;
        if (y1 > lo) lo = y1;
    }
    float off = m->place == TOP ? (float)hi - top : m->place == MID ? (float)(hi + lo) / 2 - (top + bottom) / 2
                                                                  : (float)PORT_T3D_FEET - GROUND * SCALE;
    st.off = !st.shown || gap > 10 ? off : st.off + (off - st.off) * 0.35f;
    st.shown = 1;

    /* the sprite's own turn (slopes, spins): the same formula as its corners */
    float ang = (float)(*(const int *)(o + 0x8c) & 255) * 16, sn = sine(ang), cs = sine(ang + 1024);
    for (int i = 0; i < n; i++)
        for (int j = 0; j < 3; j++) {
            float x = t[i].x[j], y = t[i].y[j] + st.off;
            t[i].x[j] = (float)sx + x * cs + y * sn;
            t[i].y[j] = (float)sy - x * sn + y * cs;
        }

    /* the marker, where the sprite's parts go; in the game's packet buffer (the links have 24 bits) */
    int at = (((signed char)o[0x0f]) + z) << 2;
    if (at < 0) at = 0;
    u32 *ot = (u32 *)(CURRENT_OT + 0x10 + at), *k = NEXT_PRIM;
    if ((unsigned)((char *)ot - CURRENT_OT) >= 0xca0) return;
    k[0] = *ot | 0x02000000u;
    k[1] = PORT_T3D_MARK;
    k[2] = (u32)turn;
    *ot = (u32)(uintptr_t)k;
    NEXT_PRIM = k + 3;
    turn = (turn + 1) % LISTS;
}
