/* --tomba3d DISC (port only, off by default): Tombi! 2's 3D Tomba in place of the side view's sprite.

   DISC is the player's own Tombi! 2 disc (a raw .bin / .img, a 2048-byte .iso, or a folder with its extracted files:
   MAIN.EXE, CD/TOMBA2.IDX, .DAT, .IMG).  The model, its textures and its poses are read from it at start; nothing of
   it is in this repository.  The formats come from the Tombi! 2 decompilation (2tombi2decomp, src/main/main.c):
     - IDX sector 1 = the resident set: u32 IMG start, end, DAT start, end, n, n x (group << 24 | offset), and at word
       0x40 the DAT ranges of Tomba's models (one per outfit; the first is the green trousers);
     - model file: u32 (n << 16), n u32 offsets; a part: u16 triangles, u16 quads, 12 bytes, then 36-byte triangles
       (func_8007FDB0) and 44-byte quads (func_8008007C);
     - MAIN.EXE: the part tree (parent, x, y, z);
     - group 4 = the poses: u32 (flags << 24 | offset) each, 12-bit angles (func_80076904); only tools/tomba3d_fit reads
       them (T3D_FIT), as examples of how the joints bend.

   The game goes on as ever: its own sprite is worked out (and only not linked, port_tomba3d_hides).  tomba3d_poses.inc
   has a pose for each of its drawings of Tomba (turns of the parts, place, eyes, mouth, hands), fitted to the drawing by
   tools/tomba3d_fit: the model does what the sprite does, when it does it, and moves smoothly from one to the next.

   Drawing: one marker packet goes to the sprite's place in the ordering table.  When the list is drawn the marker
   calls port_tomba3d_list (shims/gpu.c port_t3d_draw): the 64 x 195 words of texture and palettes are swapped into
   VRAM, the triangles drawn far to near (they share the sprite's depth, as the sprite did), and VRAM put back. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port_runtime.h"
#include "port_version.h"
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
/* Reads a 32-bit value from a file. */
static u32 rd32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }
/* Reads a 16-bit value with sign from a file. */
static int rd16(const u8 *p) { return (int16_t)(p[0] | p[1] << 8); }

typedef struct { FILE *f; int raw; } Iso;
/* Reads a part of a disc image. */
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
/* Reads a file of the disc of Tomba! 2. */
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
#define PARTS 15                /* (two more, 15 and 16, the ponytail: the first game's Tomba has none) */
#define MODELS 21
#define POSES 1200
typedef struct { short v[4][3]; u8 c[4][3], uv[4][2]; u16 clut; u8 n, plain; } Face;   /* plain: not shaded */
typedef struct { Face *f; int n; } Mesh;
/* rot: quaternions (w, x, y, z).  Between two poses the three angles cannot be blended one by one: the same turn is
   written with other angles in the next pose (x + 180, 180 - y, z + 180) and the part would spin on the way */
typedef struct { float rot[PARTS][4], x, y; } Pose;     /* x, y: pixels */
static float sine(float a);
#ifdef T3D_FIT
static void turned(float *q, const float *r);
#endif
#define OPEN_HAND 19            /* and 20: the second game's other pair of hands */
static Mesh mesh[MODELS];
static short tree[PARTS][4];
static u16 tex[PORT_T3D_H][PORT_T3D_W];
static u16 cluts[11];
static int clut_n, state;      /* state: 0 not tried, 1 ready, -1 no */

#define TEX_ROWS 72
#define EYES (TEX_ROWS + 16)       /* the first game's eye, drawn here at twice the detail: two rows of 48 */
#define CLUTS (EYES + 96)          /* then a row for each palette */
#define SHADE 88                /* what is kept of the model's painted light, of 128, and what is added to it */
#define LIGHT 38

/* Row of a palette in the texture, added if it is new. */
static int clut_row(u16 id)
{
    for (int i = 0; i < clut_n; i++) if (cluts[i] == id) return i;
    if (clut_n == 11) return -1;
    cluts[clut_n] = id;
    return clut_n++;
}

/* Reads the faces of a 3D part. */
int port_t3d_part(const u8 *m, unsigned size, int i, PortT3dFace **out)
{
    if (size < 4 || i < 0 || (u32)i >= rd32(m) >> 16 || size < 8 + 4 * (u32)i) return -1;
    u32 o = rd32(m + 4 + 4 * i);
    if (o > size || size - o < 16) return -1;
    int nt = (u16)rd16(m + o), nq = (u16)rd16(m + o + 2);
    const u8 *p = m + o + 16;
    if (nt + nq > 400 || p + nt * 36 + nq * 44 > m + size) return -1;
    PortT3dFace *f = *out = calloc((size_t)(nt + nq) + 1, sizeof *f);
    if (!f) return -1;
    for (int k = 0; k < nt + nq; k++, f++) {
        int q = k >= nt;
        static const u8 at3[3][3] = { { 16, 18, 20 }, { 24, 26, 22 }, { 28, 30, 32 } };
        static const u8 at4[4][3] = { { 20, 22, 24 }, { 28, 30, 26 }, { 32, 34, 36 }, { 40, 42, 38 } };
        u32 c0 = rd32(p), c1 = rd32(p + 4);
        u32 c[4] = { q ? c0 & 0xF0F0F0 : c0, q ? c0 << 4 & 0xF0F0F0 : c1 & 0xF0F0F0,
                     q ? c1 & 0xF0F0F0 : c1 << 4 & 0xF0F0F0, c1 << 4 & 0xF0F0F0 };
        const u8 *t[4] = { p + 8, p + 12, q ? p + 16 : p + 34, p + 18 };
        f->n = q ? 4 : 3;
        f->clut = (u16)rd16(p + 10);
        f->page = (u16)rd16(p + 14);
        for (int j = 0; j < f->n; j++) {
            for (int a = 0; a < 3; a++) {
                f->v[j][a] = (short)rd16(p + (q ? at4[j][a] : at3[j][a]));
                f->c[j][a] = (u8)(c[j] >> 8 * a);
            }
            f->uv[j][0] = t[j][0];
            f->uv[j][1] = t[j][1];
        }
        p += q ? 44 : 36;
    }
    return nt + nq;
}

/* Reads the 3D parts of the player. */
static int load_meshes(const u8 *m, u32 size)
{
    if (size < 4 + 4 * MODELS || rd32(m) >> 16 != MODELS) return 0;
    for (int i = 0; i < MODELS; i++) {
        PortT3dFace *d;
        int n = port_t3d_part(m, size, i, &d);
        if (n < 0) return 0;
        Face *f = mesh[i].f = calloc((size_t)n + 1, sizeof *f);
        mesh[i].n = n;
        for (int k = 0; k < n; k++, f++) {
            int row = clut_row(d[k].clut);
            if (row < 0) return 0;
            f->clut = (u16)row;
            f->n = d[k].n;
            memcpy(f->v, d[k].v, sizeof f->v);
            memcpy(f->c, d[k].c, sizeof f->c);
            memcpy(f->uv, d[k].uv, sizeof f->uv);
            /* the page's rows used: 0..71, and 136..151 (the armlet), which go right under them */
            for (int j = 0; j < f->n; j++) if (f->uv[j][1] >= 136) f->uv[j][1] = (u8)(f->uv[j][1] - 136 + TEX_ROWS);
        }
        free(d);
    }
    return 1;
}

#ifdef T3D_FIT
static Pose *poses;
static int pose_n;
/* Reads the poses of the player. */
static int load_poses(const u8 *b, u32 size)
{
    poses = calloc(POSES, sizeof *poses);
    for (int k = 0; k < POSES && 4 * (u32)k + 4 < size; k++) {
        u32 w = rd32(b + 4 * k), o = w & 0xFFFFFF, fl = w >> 24, nib = 0;
        int n = fl & 0x3F;
        if (n < PARTS || n > 19 || o + (n * (fl & 0x40 ? 9 : 5) + 10) > size) break;
#define NIB(i) (b[o + (i) / 2] >> ((i) & 1 ? 0 : 4) & 15)
#define TWELVE() (nib += 3, NIB(nib - 3) << 8 | NIB(nib - 2) << 4 | NIB(nib - 1))
        if (fl & 0x80) nib = fl & 0x40 ? 18 : 9;                /* the root's place */
        for (int i = 0; i < PARTS; i++) {
            float r[3];
            for (int a = 0; a < 3; a++) r[a] = (float)TWELVE();
            turned(poses[k].rot[i], r);
            if (fl & 0x40) nib += 9;                            /* the part's size */
        }
        pose_n = k + 1;
    }
    return pose_n > 1100;
}
#endif

/* Reads from the program how the parts are joined. */
static int load_exe(const u8 *x, u32 size)
{
    static const short TREE0[8] = { -1, -10, 23, 0, 0, 5, -51, 0 };
    for (u32 o = 0x800; o + 0x1000 < size; o += 4) {
        int k = 0;
        while (k < 8 && rd16(x + o + 2 * (u32)k) == TREE0[k]) k++;
        if (k < 8) continue;
        for (int i = 0; i < PARTS; i++) {
            for (int a = 0; a < 4; a++) tree[i][a] = (short)rd16(x + o + 8 * (u32)i + 2 * (u32)a);
            if (tree[i][0] >= i) return 0;
        }
        return 1;
    }
    return 0;
}

/* the resident images: u32 n, n x (x, y, w, h, u32 packed size), the packed data at 0x800 (f_DecompressPackedAreaImage) */
static int load_images(const u8 *b, u32 size, u16 (*v)[1024])
{
    static const int back[8][2] = { { 0, 0 }, { -1, 0 }, { 0, -1 }, { -1, -1 }, { -2, -1 }, { -3, -1 }, { 1, -1 }, { 2, -1 } };
    u32 at = 0x800;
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
    return 1;
}
/* Reads the player's texture. */
static int load_texture(const u8 *b, u32 size)
{
    u16 (*v)[1024] = calloc(512, sizeof *v);                    /* (1 MB: not a static, the 3DS build has little room) */
    if (!v || !load_images(b, size, v)) {
        free(v);
        return 0;
    }
    /* page 0x17 = VRAM (448, 256) */
    for (int j = 0; j < TEX_ROWS + 16; j++) memcpy(tex[j], &v[256 + (j < TEX_ROWS ? j : j - TEX_ROWS + 136)][448], 128);
    for (int i = 0; i < clut_n; i++) memcpy(tex[CLUTS + i], &v[cluts[i] >> 6 & 511][(cluts[i] & 63) * 16], 32);
    free(v);
    return 1;
}

/* ------------------------------------------------------------------ the first game's look */
/* The model's palettes are painted with the colours of the two palettes the sprite has at this moment, as the trousers put
   on in the menu (and what turns his hair or all of him another colour) only change those: five tones of each, dark to
   light, by their place in the sprite's palettes */
enum { HAIR, FLESH, CLOTH, AS_IT_IS = 255 };
static const u8 TONES[3][5] = { { 9, 10, 11, 12, 13 }, { 3, 4, 6, 7, 8 }, { 9, 10, 11, 12, 13 } };
static struct { u8 kind; short at; } paint[11][16];         /* of each colour of the model's: which tones, and where between them (256ths) */
static void classify(int row, int i, int cloth)
{
    u16 p = tex[CLUTS + row][i];
    int r = (p & 31) << 3, g = (p >> 5 & 31) << 3, b = (p >> 10 & 31) << 3, y = (r * 77 + g * 150 + b * 29) >> 8;
    int hi = r > g ? r : g, lo = r < g ? r : g, at, kind;
    if (b > hi) hi = b;
    if (b < lo) lo = b;
    paint[row][i].kind = AS_IT_IS;
    if (cluts[row] == 0x78DF) return;                           /* the open mouth */
    if (hi - lo < 24 && !cloth) return;                         /* greys: the teeth */
    if (cloth && g <= r + 8) kind = CLOTH, at = y * 3;          /* the shorts' torn white seams: the sprite's are plain */
    else if (g > r) kind = CLOTH, at = (g - 72) * 4 * 256 / 80;
    else if (b >= g) kind = HAIR, at = (y - 40) * 4 * 256 / 125;
    else kind = FLESH, at = (y - 40) * 4 * 256 / 190;
    paint[row][i].kind = (u8)kind;
    paint[row][i].at = (short)(at < 0 ? 0 : at > 1023 ? 1023 : at);
}
/* upper, lower: the sprite's palettes, of the head and arms and of the trousers and legs */
const unsigned short *port_tomba3d_texture(const unsigned short *upper, const unsigned short *lower)
{
    static u16 had[2][16];
    static int painted;
    if (painted && !memcmp(had[0], upper, 32) && !memcmp(had[1], lower, 32)) return &tex[0][0];
    painted = 1;
    memcpy(had[0], upper, 32);
    memcpy(had[1], lower, 32);
    for (int row = 0; row < clut_n; row++)
        for (int i = 0; i < 16; i++) {
            int kind = paint[row][i].kind, at = paint[row][i].at;
            if (kind == AS_IT_IS) continue;
            const u16 *from = kind == CLOTH ? lower : upper;
            int dark = from[TONES[kind][at >> 8]], light = from[TONES[kind][(at >> 8) + 1]];
            u16 *to = &tex[CLUTS + row][i], o = *to & 0x8000;
            for (int a = 0; a < 15; a += 5) {
                int d = (dark >> a & 31) * 255 / 31, l = (light >> a & 31) * 255 / 31;
                o |= (u16)(((d + (((l - d) * (at & 255)) >> 8)) >> 3) << a);
            }
            *to = o ? o : 0x0421;                               /* (0 would be a hole) */
        }
    return &tex[0][0];
}

/* the face of the first game's, drawn after its sprites: which one goes with which drawing is in tomba3d_poses.inc */
enum { LIDDED, WIDE, POP, CRY, SQUINT, SHUT, JOY, FROWN, EYE_KINDS };        /* eyes: under a flat brow / round / popping out /
                                                           sad, a tear / screwed up / shut / laughing, only the brow / frowning */
enum { NONE, SMALL, GRIN, LAUGH, OPEN, TEETH, BARE = 8, BGRIN = GRIN + BARE, BLAUGH, BOPEN };        /* the mouth: as a rule he has
                        none; OPEN = the second game's open head, with two fangs; TEETH = with the whole row; B... = without any */

/* Turns a 24-bit colour into 15 bits. */
static u16 rgb15(const u8 *c) { return (u16)(c[0] >> 3 | c[1] >> 3 << 5 | c[2] >> 3 << 10); }
/* Writes a point of the texture. */
static void dot(int u, int v, int c)
{
    u8 *q = &((u8 *)tex)[v * 128 + u / 2];
    *q = (u8)(u & 1 ? (*q & 15) | c << 4 : (*q & 240) | c);
}
/* Checks if the mouth is open. */
static int open_head(int mouth) { return (mouth & 7) >= OPEN; }
/* Checks if the eyes come out of the head. */
static int popping(int eyes) { return eyes == WIDE || eyes == POP; }
#define TOOTH 1                 /* colours: white with the skin's palette, black with the eyes' (a mouth without teeth) */
#define WHITE 5
#define SKIN 14
/* under the texture, at twice its detail: the eyes, 28 texels wide (column 0 = the nose's side), and the muzzles */
#define MUZZLE 100
static void face_at(int eye, int kind, int *u, int *v)      /* where one is, from the first */
{
    *u = !eye ? 64 * (kind & 1) : kind >= JOY ? 227 : 32 * (kind % 3);
    *v = !eye ? 48 * (kind >> 1) : kind >= JOY ? 48 * (kind - JOY) : 48 * (kind / 3);
}
/* his one eyebrow: right across both eyes, without a gap between them: its middle, at
   u texels from the nose.  Only the eyes that pop out are without it */
static float brow(int kind, float u)
{
    float arch = 0.02f * (u - 12) * (u - 12), dip = u < 5 ? 5 - u : 0;
    switch (kind) {
    case WIDE: return 10.5f + arch;
    case JOY: return 13 + arch;
    case CRY: return 14 + 0.3f * u;
    case SHUT: return 17;
    case FROWN: return 17 + 0.8f * dip;
    case POP: return -9;
    case SQUINT: return 12 + 0.7f * arch;
    default: return 11.5f + 1.2f * arch;           /* round over each eye: a straight one looks angry */
    }
}
static int eye_row = -1, skin_row = -1;
/* Draws the eyes and mouths that the game does not have. */
static void draw_face(void)
{
    static const u8 black[3] = { 16, 8, 16 }, white[3] = { 255, 255, 255 }, tear[3] = { 176, 224, 255 }, tongue[3] = { 131, 32, 24 };
    int du, dv;
    u16 *k = tex[CLUTS + eye_row], *f = tex[CLUTS + skin_row];
    k[0] = rgb15(black);
    k[TOOTH] = k[0];
    k[2] = rgb15(tongue);
    k[WHITE] = rgb15(white);
    k[4] = rgb15(tear);
    for (int i = 0; i < 6; i++) if (i != 3) paint[eye_row][i].kind = AS_IT_IS;
    for (int i = 0; i < 3; i++) paint[skin_row][i].kind = AS_IT_IS;
    k[10] = f[10], paint[eye_row][10] = paint[skin_row][10];
    k[SKIN] = f[SKIN], paint[eye_row][SKIN] = paint[skin_row][SKIN];
    f[0] = k[0];
    for (int kind = LIDDED; kind < EYE_KINDS; kind++) {
        face_at(1, kind, &du, &dv);
        for (int v = 0; v < 48; v++)
            for (int u = 0; u < 28; u++) {
                float x = ((float)u - 12.5f) / 13.5f, y = ((float)v - 24) / 15.5f, a = ((float)u - 8.5f) / 3.3f, b = ((float)v - 25) / 3.4f;
                float ab = x < 0 ? -x : x, in = (x < 0 ? 0.6f : 1) * x * x + y * y, over = (float)v - brow(kind, (float)u);
                int c = in >= 1 ? 2 : 1;
                if (c == 1 && a * a + b * b < 1) c = 0;
                if (kind == CRY) {                              /* wet: a glint in the pupil, a tear down the cheek */
                    float d = ((float)u - 20) / 3.6f, e = ((float)v - 41) / 5;
                    if (u >= 7 && u <= 8 && v >= 23 && v <= 24) c = 1;
                    if (v > 41 ? d * d + e * e < 1 : v > 33 && d * d < ((float)v - 33) / 8) c = 4;
                }
                if (kind == SQUINT) {                           /* white, with > or < across it */
                    float d = y < 0 ? -y : y, e = d - 0.45f * (x + 0.8f) * 0.7f;
                    c = in >= 1 || d > 0.72f ? 2 : ab < 0.8f && e > -0.13f && e < 0.13f ? 0 : 1;
                } else if (kind == SHUT) {                      /* a hanging line */
                    float e = y - 0.35f + 0.4f * x * x;
                    c = ab < 0.92f && e > -0.13f && e < 0.13f ? 0 : 2;
                } else if (kind == JOY) {                       /* the cheeks hide them: only the brow */
                    c = 2;
                }
                if (popping(kind)) c = (a - 0.7f) * (a - 0.7f) + b * b < 0.36f ? 0 : over < 8.5f ? 0 : 1;
                if (popping(kind) ? u == 27 && v > 40 : over < 0) c = 2;       /* (a texel of skin for what is behind the balls) */
                if (over > -2.6f && over < 3 && u < 27) c = 0;
                dot(u + du, EYES + dv + v, c == 1 ? WHITE : c == 2 ? SKIN : c);
            }
    }
    f[TOOTH] = k[WHITE];                                /* (free colours of the skin's) */
    f[2] = rgb15(tongue);
    for (int m = NONE; m <= LAUGH; m++) {               /* the muzzle without a mouth, with a small one, a wide one, a laugh */
        face_at(0, m, &du, &dv);
        for (int v = 0; v < 32; v++)
            for (int u = 0; u < 62; u++) {
                float x = ((float)u - 30) / 13, y = ((float)v - 19) / 5, a = ((float)u - 30) / 29, b = ((float)v - 12) / 14;
                int c = v >= 8 && v <= 9 && u >= 28 && u <= 32 ? 10 : 14, side = u < 30 ? 30 - u : u - 30;      /* (the nose's shadow) */
                if (m == SMALL && x * x + y * y < 1) c = 0;
                if (m == GRIN && v >= 12 && a * a + b * b < 1) c = v <= 16 && side >= 16 && side <= 19 ? TOOTH : 0;
                if (m == LAUGH) {                       /* flat above with two fangs, round below with the tongue */
                    b = ((float)v - 8) / 21;
                    if (v >= 8 && a * a + b * b < 1) {
                        float d = ((float)v - 30) / 9;
                        c = v <= 14 && side >= 19 && side <= 23 ? TOOTH : x * x + d * d < 1 ? 2 : 0;
                    }
                }
                dot(MUZZLE + du + u, EYES + dv + v, c);
            }
    }
    for (int v = 0; v < 16; v++) for (int u = 16; u < 47; u++) dot(u, v, 14);   /* the open head's: no scratches */
    /* the open mouth: black, a row of teeth above with two fangs, a dark tongue */
    int m = clut_row(0x78DF);
    if (m >= 0) {
        for (int v = 32; v < 48; v++)
            for (int u = 172; u < 200; u++) {
                float x = ((float)u - 186.5f) / 5.5f, y = ((float)v - 47) / 4.5f;
                dot(u, v, v <= 33 || (v <= 38 && (x < -1.3f || x > 1.3f) && x > -1.9f && x < 1.9f) ? TOOTH : x * x + y * y < 1 ? 2 : 0);
            }
        tex[CLUTS + m][0] = k[0];
        tex[CLUTS + m][TOOTH] = k[WHITE];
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

/* the eyes that pop out: a ball for each, over the head's own flat ones */
static Face ball_faces[2 * 5 * 10];
static const Mesh balls = { ball_faces, 2 * 5 * 10 };
/* Builds the round eyes. */
static void make_balls(void)
{
    static const float RING[6] = { 0, 22, 45, 70, 95, 125 };
    for (int side = 0; side < 2; side++)
        for (int r = 0; r < 5; r++)
            for (int s = 0; s < 10; s++) {
                Face *f = &ball_faces[(side * 5 + r) * 10 + s];
                f->n = 4;
                f->plain = 1;
                f->clut = (u16)eye_row;
                for (int j = 0; j < 4; j++) {                       /* (seen from the front the right way round on both) */
                    int k = side ? j ^ 1 : j;
                    float t = RING[r + (k >> 1)] * 4096 / 360, p = (float)(s + (k & 1)) * 4096 / 10;
                    float out = sine(t) * sine(p), up = sine(t) * sine(p + 1024), far = RING[r + (k >> 1)] / 128;
                    float u = 12.5f + 13.5f * far * sine(p), v = 24 - 15.5f * far * sine(p + 1024);
                    f->v[j][0] = (short)(34 + 17 * sine(t + 1024));
                    f->v[j][1] = (short)(-50 - 18 * up);
                    f->v[j][2] = (short)((side ? 1 : -1) * (14 + 15 * out));
                    f->uv[j][0] = (u8)(u < 0 ? 0 : u > 26 ? 26 : u);
                    f->uv[j][1] = (u8)(EYES + v);
                    for (int a = 0; a < 3; a++) f->c[j][a] = (u8)(r + (k >> 1) < 3 ? 128 : r + (k >> 1) == 3 ? 116 : 96);
                }
            }
}
/* where a corner of the head's gets its texel with these eyes and this mouth; the palette's row */
static int dress(const Face *s, int j, int eyes, int mouth, u8 *uv)
{
    int du = 0, dv = 0, eye = s->clut == eye_row, own = s >= ball_faces && s < ball_faces + 2 * 5 * 10;
    uv[0] = s->uv[j][0];
    uv[1] = s->uv[j][1];
    if (eye) {
        face_at(1, eyes, &du, &dv);
        if (popping(eyes) && !own) uv[0] = 27, uv[1] = EYES + 44;
    } else if (open_head(mouth)) {
        if (s->clut != clut_row(0x78DF)) return s->clut;
        if (mouth != TEETH && uv[1] < 34) uv[1] = 34;              /* (without the row) */
        return mouth & BARE ? eye_row : s->clut;
    } else if (s->clut == skin_row)
        face_at(0, mouth & 7, &du, &dv);
    else
        return s->clut;
    uv[0] = (u8)(uv[0] + du);
    uv[1] = (u8)(uv[1] + dv);
    return !eye && mouth & BARE ? eye_row : s->clut;
}

static float root_of(float n)                       /* 1 / sqrt(n), no libm */
{
    float u = 1;
    if (n <= 0) return 0;
    while (u * u * n > 2) u /= 2;
    while (u * u * n < 0.5f) u *= 2;
    for (int k = 0; k < 5; k++) u *= 1.5f - 0.5f * n * u * u;
    return u;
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
        for (int k = 0; k < 16; k++) classify(i, k, cluts[i] == 0x795F);
    /* the open mouth: as big as the first game's, the chin further down */
    for (int f = 0; f < mesh[18].n; f++)
        for (int j = 0; j < 4; j++) {
            short *v = mesh[18].f[f].v[j];
            if (v[0] == 25 && v[1] == 0) v[0] = 31, v[1] = 16, v[2] = (short)(v[2] * 3 / 2);
            else if (v[0] == 16 && v[1] == -16) v[1] = -10;
        }
    if (eye_row >= 0 && skin_row >= 0) draw_face(), make_balls();
    /* its painted shading is much stronger than the sprite's */
    for (int i = 0; i < MODELS; i++)
        for (int f = 0; f < mesh[i].n; f++)
            for (int j = 0; j < 4; j++)
                for (int a = 0; a < 3; a++) mesh[i].f[f].c[j][a] = mesh[i].f[f].plain ? 128 : (u8)(LIGHT + mesh[i].f[f].c[j][a] * SHADE / 128);
}

#define HEAD 1.08f              /* the first game's is bigger; the rest is as the second game has it */

/* Loads the player's 3D model. */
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
             && load_exe(x, xs) && load_meshes(d + m0, m1 - m0)
#ifdef T3D_FIT
             && load_poses(d + p4, p5 - p4)
#endif
             && load_texture(g + rd32(w), rd32(w + 4) - rd32(w));
    }
    if (ok) restyle();
    free(x);
    free(ix);
    free(d);
    free(g);
    port_printf(ok ? "[port2] tomba3d: Tombi! 2's model read from %s (%d palettes)\n"
                   : "[port2] tomba3d: %s is not a Tombi! 2 disc this can read; the sprite stays\n",
                port_tomba3d_path, clut_n);
    return ok ? 1 : -1;
}

/* ------------------------------------------------------------------ the poses */
/* a drawing of the first game's Tomba: eyes, mouth, open hands, its place (1/8 pixel)
   and the turns of the 15 parts (quaternions, 127 = 1).  He faces right; the other way the pose is mirrored */
typedef struct { short frame; u8 eyes, mouth, open; short x, y; signed char rot[PARTS][4]; } Drawn;
static const Drawn DRAWN[] = {
#ifndef T3D_FIT
#include "tomba3d_poses.inc"
#endif
};
#define DRAWINGS (int)(sizeof DRAWN / sizeof DRAWN[0])
/* the water he shakes off (drawings 340 to 345): place and size, pixels */
static const struct { short frame; signed char x, y, w, h; } DROPS[] = {
#ifndef T3D_FIT
#include "tomba3d_drops.inc"
#endif
};

typedef struct { short pose, box, arg; u16 dur; } T1Step;
#define RIDER 345               /* the drawings of the motocross's rider are 370 to 389 here (tools/tomba3d_fit/drawings.py) */

/* the drawing of a frame of the game's table; the burnt ones are others over again.  tint: 1 burnt, 2 struck by lightning */
static const Drawn *drawing(int frame, int *tint)
{
    static const short BURNT[10] = { 283, 284, 285, 286, 287, 288, 289, 47, 48, 49 };
    *tint = 0;
#if PORT_VERSION_JP
    if (frame < 370) {
    /* the Japanese game has 366 drawings in another order: {its first, the European one's, how many}, found by comparing the
       two discs' tables (AREA00/A005.000, A004.000).  195-203, attacks in a jump, are nearly 139-147; the others are its own
       (a push, a climb, crawling) and the pose before them stays */
    static const short JP[][3] = { { 0, 0, 13 }, { 13, 14, 7 }, { 20, 22, 3 }, { 23, 9, 77 }, { 100, 75, 12 }, { 125, 87, 13 },
        { 141, 100, 39 }, { 180, 139, 15 }, { 195, 139, 9 }, { 204, 154, 74 }, { 278, 228, 41 }, { 319, 283, 11 },
        { 335, 324, 5 }, { 340, 298, 26 } };
    unsigned k = 0;
    while (k < sizeof JP / sizeof JP[0] && (frame < JP[k][0] || frame >= JP[k][0] + JP[k][2])) k++;
    if (k == sizeof JP / sizeof JP[0]) return 0;
    frame += JP[k][1] - JP[k][0];
    }
#endif
    if (frame == 339) frame = 338, *tint = 2;
    if (frame >= 346 && frame < 356) frame = BURNT[frame - 346], *tint = 1;
    for (int lo = 0, hi = DRAWINGS - 1; lo <= hi; ) {
        int m = (lo + hi) / 2;
        if (DRAWN[m].frame == frame) return &DRAWN[m];
        if (DRAWN[m].frame < frame) lo = m + 1;
        else hi = m - 1;
    }
    return 0;
}

/* Reads a pose, turned round when the player looks to the left. */
static void unpack(Pose *o, const Drawn *d, int left)
{
    static const u8 OTHER[PARTS] = { 0, 1, 5, 6, 7, 2, 3, 4, 8, 12, 13, 14, 9, 10, 11 };
    for (int i = 0; i < PARTS; i++) {
        const signed char *q = d->rot[left ? OTHER[i] : i];
        float n = 0, u;
        for (int k = 0; k < 4; k++) n += (float)(q[k] * q[k]);
        u = root_of(n);
        for (int k = 0; k < 4; k++) o->rot[i][k] = (float)q[k] * u;
        if (!left) continue;                    /* the picture turned over (x): of the body's side to side (z), which is
                                                   the same body, and half a turn for the two that hang from nothing */
        float *r = o->rot[i], w = r[0], x = r[1], y = r[2], z = r[3];
        if (tree[i][0] < 0) r[0] = y, r[1] = z, r[2] = w, r[3] = x;
        else r[1] = -x, r[2] = -y;
    }
    o->x = (float)(left ? -d->x : d->x) / 8;
    o->y = (float)d->y / 8;
}

static void turn_by(float *o, const float *a, const float *b)       /* o = a b */
{
    float r[4] = { a[0] * b[0] - a[1] * b[1] - a[2] * b[2] - a[3] * b[3], a[0] * b[1] + a[1] * b[0] + a[2] * b[3] - a[3] * b[2],
                   a[0] * b[2] - a[1] * b[3] + a[2] * b[0] + a[3] * b[1], a[0] * b[3] + a[1] * b[2] - a[2] * b[1] + a[3] * b[0] };
    memcpy(o, r, sizeof r);
}
/* an arm goes from one pose to another by where its bones point, seen from the body: blended turn by turn it swung out behind
   him.  No part of an arm turns about its own bone (z): the poses are made so (tools/tomba3d_fit/table.py) */
static void mix_arm(Pose *r, const Pose *a, const Pose *b, float t, int first)
{
    float qa[4] = { 1, 0, 0, 0 }, qb[4] = { 1, 0, 0, 0 }, up[4] = { 1, 0, 0, 0 };
    for (int i = first; i < first + 3; i++) {
        float d[3], l[3], n;
        turn_by(qa, qa, a->rot[i]);
        turn_by(qb, qb, b->rot[i]);
        d[0] = 2 * (qa[1] * qa[3] + qa[0] * qa[2]) * (1 - t) + 2 * (qb[1] * qb[3] + qb[0] * qb[2]) * t;
        d[1] = 2 * (qa[2] * qa[3] - qa[0] * qa[1]) * (1 - t) + 2 * (qb[2] * qb[3] - qb[0] * qb[1]) * t;
        d[2] = (1 - 2 * (qa[1] * qa[1] + qa[2] * qa[2])) * (1 - t) + (1 - 2 * (qb[1] * qb[1] + qb[2] * qb[2])) * t;
        n = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
        if (n > 0.0001f) {
            n = root_of(n);
            for (int k = 0; k < 3; k++) d[k] *= n;
            float w = up[0], x = -up[1], y = -up[2], z = -up[3];       /* as the part before sees it */
            float u[3] = { 2 * (y * d[2] - z * d[1]), 2 * (z * d[0] - x * d[2]), 2 * (x * d[1] - y * d[0]) };
            l[0] = d[0] + w * u[0] + y * u[2] - z * u[1];
            l[1] = d[1] + w * u[1] + z * u[0] - x * u[2];
            l[2] = d[2] + w * u[2] + x * u[1] - y * u[0];
            if (l[2] > -0.999f) {
                n = root_of(2 + 2 * l[2]);
                r->rot[i][0] = (1 + l[2]) * n, r->rot[i][1] = -l[1] * n, r->rot[i][2] = l[0] * n, r->rot[i][3] = 0;
            }
        }
        turn_by(up, up, r->rot[i]);
    }
}
/* Mixes two poses. */
static void mix(Pose *o, const Pose *a, const Pose *b, float t)
{
    Pose r;
    r.x = a->x + (b->x - a->x) * t;
    r.y = a->y + (b->y - a->y) * t;
    for (int i = 0; i < PARTS; i++) {
        const float *p = a->rot[i], *q = b->rot[i];
        float same = p[0] * q[0] + p[1] * q[1] + p[2] * q[2] + p[3] * q[3], k1 = same < 0 ? -t : t, n = 0;
        if (tree[i][0] < 0 && same < 0.4f && same > -0.4f) {    /* turning round: by the side that faces the screen */
            float h[4];
            for (int k = 0; k < 4; k++) h[k] = p[k] + q[k];
            k1 = h[1] * h[3] - h[0] * h[2] < 0 ? t : -t;
        }
        for (int k = 0; k < 4; k++) {
            r.rot[i][k] = p[k] * (1 - t) + q[k] * k1;
            n += r.rot[i][k] * r.rot[i][k];
        }
        n = root_of(n);
        for (int k = 0; k < 4; k++) r.rot[i][k] *= n;
    }
    mix_arm(&r, a, b, t, 2);
    mix_arm(&r, a, b, t, 5);
    *o = r;
}

/* ------------------------------------------------------------------ one frame */
typedef float M3[3][3];
/* Multiplies two matrices. */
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
/* Sine, without the maths library. */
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
#ifdef T3D_FIT
/* RotMatrix's turn (X * Y * Z, 4096 = a turn) as a quaternion */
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
#endif
/* Turns a rotation into a matrix. */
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
#define FAR_AWAY 1500.0f        /* the eye's distance, for a little perspective within the figure */
static PortT3dTri tris[LISTS][PORT_T3D_TRIS];
static int tri_n[LISTS];
static unsigned short tri_clut[LISTS][2];
static int turn;

static struct {
    int shown, left, eyes, mouth, open, tint, drawing;
    Pose now;
    unsigned frame;
} st;

/* Sorts the triangles by distance. */
static int nearer(const void *a, const void *b)
{
    float d = ((const PortT3dTri *)b)->z - ((const PortT3dTri *)a)->z;
    return d < 0 ? -1 : d > 0;
}

/* The triangles of a player that has been asked for. */
const PortT3dTri *port_tomba3d_list(unsigned i, int *n, unsigned *clut)
{
    if (i >= LISTS) return 0;
    *n = tri_n[i];
    clut[0] = tri_clut[i][0];
    clut[1] = tri_clut[i][1];
    return tris[i];
}

/* Checks if the 3D model takes the place of the sprite. */
int port_tomba3d_hides(void)
{
    if (!port_tomba3d_path) return 0;
    if (!state) state = load();
    return state > 0;
}

/* The disc of Tomba! 2, when its models are in use. */
const char *port_tomba3d_disc(void) { return port_tomba3d_hides() ? port_tomba3d_path : 0; }

/* the middle of each hand on the screen, for the weapons' cord */
static struct { float at[2][2]; int frame; } hands = { { { 0 } }, -1 };
/* Place of the player's hand on the screen. */
int port_tomba3d_hand(float *x, float *y)
{
    float best = 0;
    int k = -1;
    if (hands.frame != port_frame) return 0;
    for (int i = 0; i < 2; i++) {
        float dx = hands.at[i][0] - *x, dy = hands.at[i][1] - *y, d = dx * dx + dy * dy;
        if (k < 0 || d < best) k = i, best = d;
    }
    *x = hands.at[k][0];
    *y = hands.at[k][1];
    return 1;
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

/* two postures, not one that moves a little: some part is turned by more than 56 degrees */
static int apart(const Pose *a, const Pose *b)
{
    for (int i = 0; i < PARTS; i++) {
        const float *p = a->rot[i], *q = b->rot[i];
        float same = p[0] * q[0] + p[1] * q[1] + p[2] * q[2] + p[3] * q[3];
        if (same < 0.88f && same > -0.88f) return 1;
    }
    return 0;
}

/* what is on the screen now: its drawing's pose, on its way to the next one's in the step's last ticks (to one far from it,
   only half way and in the last two, or it would be there before the drawing is) */
static int wanted(const u8 *o, int left, int rider, Pose *want)
{
    const T1Step *e = *(const T1Step *const *)(o + 0x24), *next = e + 1;
    int tint, other, dur = e->dur & 0x3FFF, go = dur < 4 ? dur : 4, still = *(const short *)(o + 0x2c);
    const Drawn *d = drawing(e->pose + rider, &tint), *n;
    if (!d) return 0;
    st.eyes = d->eyes;
    st.mouth = d->mouth;
    st.open = d->open;
    st.tint = tint;
    st.drawing = d->frame;
    unpack(want, d, left);
    if (e->dur & 0x8000) return 1;
    if (e->dur & 0x4000) {                      /* back to an earlier step */
        next = (const T1Step *)(uintptr_t)rd32((const u8 *)(e + 1));
        if (next > e || next < e - 24) return 1;
    }
    if (go > 0 && still >= 0 && still < go && (n = drawing(next->pose + rider, &other)) && n != d) {
        Pose to;
        unpack(&to, n, left);
        if (!apart(want, &to)) mix(want, want, &to, (float)(go - still) / (float)go);
        else if (go > 2 && still < 2) mix(want, want, &to, (float)(2 - still) / 4);
    }
    return 1;
}

/* Checks if the pose is one of an attack. */
static int attacking(int d) { return d >= 139 && d <= 168; }
/* Checks if the pose is one of a throw. */
static int throwing(int d) { return (d >= 148 && d <= 150) || (d >= 163 && d <= 165); }

static int draw(const u8 *o, int left, int rider, int sx, int sy, int z, float size, unsigned upper, unsigned lower);

/* the end of drawPlayerSpriteDefault: (sx, sy) = the player's place on the screen, z = its ordering table depth */
void port_tomba3d_draw(void *obj, int sx, int sy, int z)
{
    const u8 *o = obj;
    show_all(obj);
    if (!port_tomba3d_hides()) return;
    draw(o, (o[0x9d] ? PLAYER_EXT[7] : o[0x2e]) & 1, 0, sx, sy, z, 1,
         *(const unsigned short *)(o + 0x08), *(const unsigned short *)(o + 0xc4));     /* the sprite's palettes: src/drawPlayerSpriteDefault.c */
}

/* drawObjectSpriteRotScaled: is it Tomba on the bike of the motocross (area 6, src/x006/updateL3Type3BObject.c)?  Then he is drawn
   here, size / 4096 as big, and 1 is returned.  He has 20 drawings of his own, 25 to 44 of that area's table: RIDER + those
   in the poses */
int port_tomba3d_rider(void *obj, int xy, int z, int size)
{
    const u8 *o = obj, *bank = *(const u8 *const *)(o + 0x3c);
    if (o[2] != 0x3b || !bank || !port_tomba3d_path) return 0;
    int f = **(const u16 *const *)(o + 0x24);
    if (f < 25 || f > 44 || rd16(bank + 4 * f) != 2) return 0;
    const u8 *part = bank + (u16)rd16(bank + 4 * f + 2);
    if ((u16)rd16(part + 2) != 0x7C49 || (u16)rd16(part + 18) != 0x7C09 || !port_tomba3d_hides()) return 0;    /* (his palettes) */
    return draw(o, o[0x2e] & 1, RIDER, (short)xy, xy >> 16, o[0x0b] ? 0 : z, (float)size / 4096, 0x7C09, 0x7C49);
}

/* Makes the triangles of the player for a pose. */
static int draw(const u8 *o, int left, int rider, int sx, int sy, int z, float size, unsigned upper, unsigned lower)
{
    int snap = !st.shown || (unsigned)port_frame - st.frame > 10 || left != st.left;     /* (he turns round in one picture) */
    st.left = left;
    st.frame = (unsigned)port_frame;
    int was = st.drawing;
    Pose want;
    if (wanted(o, left, rider, &want)) {
        if (snap) st.now = want;
        else                                    /* (a new posture is there at once, as the drawing is; small moves are smoothed; an
                                                   attack is there with the weapon: the cord starts at the hand in the same picture) */
            mix(&st.now, &st.now, &want, throwing(st.drawing) || (was != st.drawing && attacking(st.drawing)) ? 1
                                         : apart(&st.now, &want) ? 0.85f : 0.5f);
        st.shown = 1;
    }
    if (!st.shown) return 0;

    /* the parts */
    M3 rot[PARTS];
    float pos[PARTS][3];
    for (int i = 0; i < PARTS; i++) {
        int up = tree[i][0];
        matrix(rot[i], st.now.rot[i]);
        if (up < 0) {
            pos[i][0] = st.now.x / SCALE;
            pos[i][1] = st.now.y / SCALE;
            pos[i][2] = 0;
            continue;
        }
        for (int a = 0; a < 3; a++)
            pos[i][a] = pos[up][a] + rot[up][a][0] * tree[i][1] + rot[up][a][1] * tree[i][2] + rot[up][a][2] * tree[i][3];
        mul(rot[i], rot[up], rot[i]);
    }
    static const u8 TINT[3][3] = { { 128, 128, 128 }, { 78, 60, 58 }, { 40, 150, 40 } };      /* of 128 */
    PortT3dTri *t = tris[turn];
    int n = 0;
    for (int e = 0; e < PARTS + (popping(st.eyes) && eye_row >= 0); e++) {
        int i = e < PARTS ? e : 1, hand = i == 4 || i == 7;
        const Mesh *g = e == PARTS ? &balls : &mesh[i == 1 && open_head(st.mouth) ? 18 : hand && st.open ? OPEN_HAND + (i == 7) : i];
        float mid[2] = { 0, 0 };
        int corners = 0;
        for (int f = 0; f < g->n; f++) {
            const Face *s = &g->f[f];
            float p[4][3];
            for (int j = 0; j < s->n; j++) {
                for (int a = 0; a < 3; a++)
                    p[j][a] = (rot[i][a][0] * s->v[j][0] + rot[i][a][1] * s->v[j][1] + rot[i][a][2] * s->v[j][2]) * (i == 1 ? HEAD : 1)
                              + pos[i][a];
                float k = SCALE * FAR_AWAY / (FAR_AWAY + p[j][2]);
                p[j][0] *= k;
                p[j][1] *= k;
                mid[0] += p[j][0];
                mid[1] += p[j][1];
                corners++;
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
                    const u8 *tint = TINT[st.tint == 1 && s->plain ? 0 : st.tint];      /* (burnt, his eyes stay white) */
                    for (int k = 0; k < 3; k++) {
                        int w = s->c[q[j]][k] * tint[k] >> 7;
                        t[n].rgb[j][k] = (u8)(w > 255 ? 255 : w);
                    }
                    memcpy(t[n].uv[j], s->uv[q[j]], 2);
                    if (i == 1) t[n].clut = (unsigned short)(dress(s, q[j], st.eyes, st.mouth, t[n].uv[j]) + CLUTS);
                }
                n++;
            }
        }
        if (hand && corners) {
            hands.at[i == 7][0] = mid[0] / (float)corners;
            hands.at[i == 7][1] = mid[1] / (float)corners;
        }
    }
    for (unsigned i = 0; i < sizeof DROPS / sizeof DROPS[0]; i++)
        for (int h = 0; h < 2 && DROPS[i].frame == st.drawing && eye_row >= 0 && n < PORT_T3D_TRIS; h++, n++) {
            int x = left ? -DROPS[i].x - DROPS[i].w : DROPS[i].x;
            t[n].z = -FAR_AWAY;                 /* before all of him */
            t[n].clut = (unsigned short)(eye_row + CLUTS);
            for (int j = 0; j < 3; j++) {       /* corners 0 1 2, 1 3 2 */
                int c = h ? "\1\3\2"[j] : j;
                t[n].x[j] = (float)(x + (c & 1 ? DROPS[i].w : 0));
                t[n].y[j] = (float)(DROPS[i].y + (c & 2 ? DROPS[i].h : 0));
                t[n].uv[j][0] = 20;             /* the white of an eye */
                t[n].uv[j][1] = EYES + 24;
                t[n].rgb[j][0] = 118;
                t[n].rgb[j][1] = t[n].rgb[j][2] = 128;
            }
        }
    qsort(t, (size_t)n, sizeof *t, nearer);
    tri_n[turn] = n;
    tri_clut[turn][0] = (unsigned short)upper;
    tri_clut[turn][1] = (unsigned short)lower;

    /* the sprite's own turn (slopes, spins): the same formula as its corners */
    float ang = (float)(*(const int *)(o + 0x8c) & 255) * 16, sn = sine(ang), cs = sine(ang + 1024);
    float ox = 0, oy = 0;
    if (rider) {                                /* the scaled sprite's parts reach a pixel and a half further forward and up */
        size *= 1.04f;
        ox = left ? -0.7f : 0.7f;
        oy = -0.7f;
    }
    for (int i = 0; i < n; i++)
        for (int j = 0; j < 3; j++) {
            float x = t[i].x[j] * size + ox, y = t[i].y[j] * size + oy;
            t[i].x[j] = (float)sx + x * cs + y * sn;
            t[i].y[j] = (float)sy - x * sn + y * cs;
        }
    for (int i = 0; i < 2; i++) {
        float x = hands.at[i][0] * size + ox, y = hands.at[i][1] * size + oy;
        hands.at[i][0] = (float)sx + x * cs + y * sn;
        hands.at[i][1] = (float)sy - x * sn + y * cs;
    }
    hands.frame = port_frame;

    /* the marker, where the sprite's parts go; in the game's packet buffer (the links have 24 bits) */
    int at = (((signed char)o[0x0f]) + z) << 2;
    if (at < 0) at = 0;
    u32 *ot = (u32 *)(CURRENT_OT + 0x10 + at), *k = NEXT_PRIM;
    if ((unsigned)((char *)ot - CURRENT_OT) >= 0xca0) return 1;
    k[0] = *ot | 0x02000000u;
    k[1] = PORT_T3D_MARK;
    k[2] = (u32)turn;
    *ot = (u32)(uintptr_t)k;
    NEXT_PRIM = k + 3;
    turn = (turn + 1) % LISTS;
    return 1;
}

/* the same readers for runtime/pigs3d.c */
u8 *port_t3d_file(const char *path, const char *dir, const char *name, unsigned *size)
{
    u32 n = 0;                                  /* (not the same type everywhere: 3DS) */
    u8 *b = disc_file(path, dir, name, &n);
    if (b) *size = n;
    return b;
}
/* Reads the pictures of a file into a texture. */
int port_t3d_images(const u8 *b, unsigned size, u16 (*v)[1024]) { return load_images(b, size, v); }
/* Sine, for the other models. */
float port_t3d_sine(float a) { return sine(a); }
/* Multiplies two matrices, for the other models. */
void port_t3d_mul(float (*o)[3], float (*a)[3], float (*b)[3]) { mul(o, a, b); }
void port_t3d_euler(float (*o)[3], const float *r)  /* RotMatrix: X * Y * Z, 4096 = a turn */
{
    float a = sine(r[0]), A = sine(r[0] + 1024), b = sine(r[1]), B = sine(r[1] + 1024), c = sine(r[2]), C = sine(r[2] + 1024);
    M3 x = { { 1, 0, 0 }, { 0, A, -a }, { 0, a, A } }, y = { { B, 0, b }, { 0, 1, 0 }, { -b, 0, B } },
       z = { { C, -c, 0 }, { c, C, 0 }, { 0, 0, 1 } };
    mul(o, x, y);
    mul(o, o, z);
}
