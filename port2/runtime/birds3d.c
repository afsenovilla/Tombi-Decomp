/* --birds3d DISC (port only, off by default): Tombi! 2's 3D Kokka bird in the place of the first game's sprite, in the first
   game's colours.

   DISC is the player's own Tombi! 2 disc, read as for --tomba3d (runtime/tomba3d.c); BIN/A04.BIN is needed too.  The model is
   the red bird of the Kujara Ranch (2tombi2decomp, func_80131F6C in src/a04/a04.c), set A04 of CD/TOMBA2.IDX:
     - group 21, the model: 17 parts, 16 of them on the figure; 2 / 16 are its heads (eyes open, shut);
     - group 22, the poses: 89, packed as Tomba's, in eleven animations;
     - BIN/A04.BIN: the part tree (parent, x, y, z).
   and for the Haunted Mansion's blue one (src/x004/updateBlackCrow.c) the big blue bird of the same place (func_8012F41C's other
   user): group 20 with a part tree of its own, and the same poses.

   The game goes on as ever (src/updateRedBird.c).  The bird is known by its sprite bank, and birds3d_map.inc has a line for
   each of its drawings.  A drawing's line is where the figure is half way through that drawing's time; before and after it is on
   its way from the last one and to the next. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "port_runtime.h"
#include "tomba3d.h"

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;

extern char *CURRENT_OT;
extern void *NEXT_PRIM;

const char *port_birds3d_path;

static u32 rd32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }
static int rd16(const u8 *p) { return (int16_t)(p[0] | p[1] << 8); }

/* ------------------------------------------------------------------ the model */
#define PARTS 16
#define MODELS 17
#define POSES 89
#define CLUTS 5
#define ROWS 128                /* the texture: at most this many rows of the page, then a row for each palette */
enum { RED_BIRD, BLUE_BIRD, KINDS };
enum { BODY, NECK, HEAD, BEAK, LEGS = 4, FEET = 5, TAIL = 6, WING_A = 8, WING_B = 12, SHUT = 16 };
typedef struct { float root[3], rot[PARTS][4]; } Pose;     /* rot: quaternions (w, x, y, z) */
typedef struct {
    int group, page, row, rows;                    /* the model's file; its texture page and the rows of it that it uses */
    u16 clut[CLUTS];                               /* belly, plumage and eyes, beak, inside of it, feet */
    short first[12];                               /* the first numbers of its part tree */
    PortT3dFace *mesh[MODELS];
    int faces[MODELS];
    short tree[PARTS][4];
    u16 tex[ROWS + CLUTS][PORT_T3D_W], colours[CLUTS][16];
    float eyes[3];                                 /* the point between them, from the head's joint */
} Kind;
static Kind kinds[KINDS] = {
    { 21, 0x18, 0, 32, { 0x7963, 0x79A3, 0x6C23, 0x6BE3, 0x6BA3 }, { -1, 0, 0, 0, 0, 47, 0, 0, 1, 4, -34, 0 } },
    { 20, 0x19, 24, 128, { 0x7867, 0x78A7, 0x7967, 0x7927, 0x78E7 }, { -1, 0, 0, 0, 0, 79, -1, 0, 1, 7, -57, 0 } },
};
static Pose *poses;
static int state;                                  /* 0 not tried, 1 ready, -1 no */

static int load_meshes(Kind *b, const u8 *m, u32 size)
{
    if (size < 4 || rd32(m) >> 16 != MODELS) return 0;
    for (int i = 0; i < MODELS; i++) {
        if ((b->faces[i] = port_t3d_part(m, size, i, &b->mesh[i])) < 0) return 0;
        for (int k = 0; k < b->faces[i]; k++) {
            PortT3dFace *f = &b->mesh[i][k];
            int row = 0;
            while (row < CLUTS && b->clut[row] != f->clut) row++;
            if (row == CLUTS || (f->page & 31) != b->page) return 0;
            f->clut = (u16)(b->rows + row);
            for (int j = 0; j < f->n; j++) {
                if (f->uv[j][1] < b->row || f->uv[j][1] >= b->row + b->rows) return 0;
                f->uv[j][1] = (u8)(f->uv[j][1] - b->row);
            }
        }
    }
    float n = 0;
    for (int k = 0; k < b->faces[HEAD]; k++)
        for (int j = 0; j < b->mesh[HEAD][k].n; j++, n++)
            for (int a = 0; a < 3; a++) b->eyes[a] += b->mesh[HEAD][k].v[j][a];
    for (int a = 0; a < 3; a++) b->eyes[a] /= n;
    return 1;
}

static int load_poses(const u8 *b, u32 size)
{
    if (!(poses = calloc(POSES, sizeof *poses))) return 0;
    for (int k = 0; k < POSES; k++) {
        if (4 * (u32)k + 4 > size) return 0;
        u32 w = rd32(b + 4 * k), o = w & 0xFFFFFF, nib = 0;
        if (w >> 24 != (0x80 | PARTS) || o + (PARTS * 9 + 10) / 2 > size) return 0;
#define NIB(i) (b[o + (i) / 2] >> ((i) & 1 ? 0 : 4) & 15)
#define TWELVE() (nib += 3, NIB(nib - 3) << 8 | NIB(nib - 2) << 4 | NIB(nib - 1))
        for (int a = 0; a < 3; a++) {
            int v = TWELVE();
            poses[k].root[a] = (float)(v & 0x800 ? v - 4096 : v);
        }
        for (int i = 0; i < PARTS; i++) {
            float t[3];
            for (int a = 0; a < 3; a++) t[a] = (float)TWELVE();
            port_t3d_turned(poses[k].rot[i], t);
        }
    }
    return 1;
}

static int load_tree(Kind *b, const u8 *x, u32 size)
{
    for (u32 o = 0; o + 8 * PARTS <= size; o += 4) {
        int k = 0;
        while (k < 12 && rd16(x + o + 2 * (u32)k) == b->first[k]) k++;
        if (k < 12) continue;
        for (int i = 0; i < PARTS; i++) {
            for (int a = 0; a < 4; a++) b->tree[i][a] = (short)rd16(x + o + 8 * i + 2 * a);
            if (b->tree[i][0] >= i) k = 0;
        }
        if (k) return 1;
    }
    return 0;
}

static int load(void)
{
    unsigned xs = 0, is = 0, ds = 0, gs = 0;
    int ok = 0;
    u8 *x = port_t3d_file(port_birds3d_path, "BIN", "A04.BIN", &xs), *ix = port_t3d_file(port_birds3d_path, "CD", "TOMBA2.IDX", &is),
       *d = port_t3d_file(port_birds3d_path, "CD", "TOMBA2.DAT", &ds), *g = port_t3d_file(port_birds3d_path, "CD", "TOMBA2.IMG", &gs);
    u16 (*v)[1024] = calloc(512, sizeof *v);
    if (x && ix && d && g && v && is >= 9 * 2048) {
        /* set A04 = the ninth sector */
        const u8 *w = ix + 8 * 2048;
        u32 dat = rd32(w + 8), end = rd32(w + 12), n = rd32(w + 16), at[3] = { 0, 0, 0 }, to[3] = { end, end, end };
        for (int k = 0; k < 3; k++)      /* the blue one, the red one, the poses */
            for (u32 i = 0; i < n && i < 500; i++) if (rd32(w + 20 + 4 * i) >> 24 == 20 + (u32)k) at[k] = dat + (rd32(w + 20 + 4 * i) & 0xFFFFFF);
        for (int k = 0; k < 3; k++)
            for (u32 i = 0; i < n && i < 500; i++) {
                u32 e = dat + (rd32(w + 20 + 4 * i) & 0xFFFFFF);
                if (e > at[k] && e < to[k]) to[k] = e;
            }
        ok = at[0] && at[1] && at[2] && end <= ds && rd32(w) < rd32(w + 4) && rd32(w + 4) <= gs && load_poses(d + at[2], to[2] - at[2])
             && port_t3d_images(g + rd32(w), rd32(w + 4) - rd32(w), v);
        for (Kind *b = kinds; ok && b < kinds + KINDS; b++) {
            u32 i = 21 - (u32)b->group;
            ok = load_tree(b, x, xs) && load_meshes(b, d + at[1 - i], to[1 - i] - at[1 - i]);
            for (int j = 0; j < b->rows; j++) memcpy(b->tex[j], &v[256 + b->row + j][(b->page & 15) * 64], sizeof b->tex[j]);
            for (int j = 0; j < CLUTS; j++) memcpy(b->colours[j], &v[b->clut[j] >> 6 & 511][(b->clut[j] & 63) * 16], 32);
        }
    }
    free(x);
    free(ix);
    free(d);
    free(g);
    free(v);
    port_printf(ok ? "[port2] birds3d: Tombi! 2's Kokka birds read from %s\n"
                   : "[port2] birds3d: %s is not a Tombi! 2 disc this can read; the sprites stay\n", port_birds3d_path);
    return ok ? 1 : -1;
}

/* ------------------------------------------------------------------ the colours */
#define LISTS 32
static PortT3dTri *pool;                           /* LISTS x PORT_BIRD_TRIS */
static struct { int n; u8 spun, kind; u16 clut; } list[LISTS];
static int turn;

/* spun: turned over since the picture before (--fps: a straight line between the two would fold it up) */
int port_birds3d_spun(unsigned i) { return i < LISTS && list[i].spun; }
const PortT3dTri *port_birds3d_list(unsigned i, int *n, unsigned *clut)
{
    if (i >= LISTS || !pool) return 0;
    *n = list[i].n;
    *clut = list[i].clut;
    return pool + i * PORT_BIRD_TRIS;
}

/* the model's palettes, their plumage and yellows painted from those of the sprite's palette at this moment (it has a darker one
   for a bird behind Tomba, and in the mansion for one further back); the greys, the eyes and the claws, take its white */
const unsigned short *port_birds3d_texture(unsigned i, const unsigned short *clut, int *rows)
{
    enum { WHITE = 1, YELLOW = 4, RED = 10, BLUE = 9 };
    Kind *b = &kinds[list[i % LISTS].kind];
    int blue = b == &kinds[BLUE_BIRD];
    for (int k = 0; k < CLUTS; k++)
        for (int j = 0; j < 16; j++) {
            u16 was = b->colours[k][j], *to = &b->tex[b->rows + k][j];
            int c[3] = { was & 31, was >> 5 & 31, was >> 10 & 31 }, main = 0, from, full, out = 0;
            *to = was;
            if (!was) continue;
            if (blue && c[2] > c[0] + 2) from = BLUE, full = 19, main = 2;
            else if (c[0] - c[2] < 3) from = WHITE, full = 31;
            else if (blue || k >= 2 || c[1] * 2 > c[0]) from = YELLOW, full = k == 4 || !k ? 26 : 30;
            else from = RED, full = 23;
            for (int a = 0; a < 3; a++) {
                int p = (clut[from] >> 5 * a & 31) * c[main] / full;
                out |= (p > 31 ? 31 : p) << 5 * a;
            }
            *to = (u16)(out ? out : 0x0421);
        }
    *rows = b->rows + CLUTS;
    return &b->tex[0][0];
}

/* ------------------------------------------------------------------ the drawings */
enum { EYE, FOOT };                                /* what (x, y) is the place of: the eyes, or the feet's middle and sole */
enum { HOVER, FLY, LOOK_ON, ATTACK, HOLD, CARRY, HOLD_ON, SIT, SIT_FRONT, STUNNED, CAUGHT, BALL, PREEN, CALL, ROUND, PECK, SIT_2, STARTLED, TAKE_OFF, DIVE, SOAR, WIND_UP };
enum { K, YAW, LEAN, LOOK, BOW, NOD, JAW, FOLD, LIFT, BACK, TUCK, SQUAT, X, Y, NUMBERS };
typedef struct {
    u8 frame, script, first, n, place;             /* script: the drawings that follow one another; poses first .. first + n - 1 go round */
    short v[NUMBERS];
} Line;
static const Line RED_LINES[] = {
#include "birds3d_map.inc"
}, BLUE_LINES[] = {
#include "birds3d_blue.inc"
};
static const Line *line_of(int kind, int frame)
{
    const Line *l = kind == BLUE_BIRD ? BLUE_LINES : RED_LINES;
    int n = kind == BLUE_BIRD ? (int)(sizeof BLUE_LINES / sizeof *l) : (int)(sizeof RED_LINES / sizeof *l);
    for (int i = 0; i < n; i++) if (l[i].frame == frame) return &l[i];
    return 0;
}

/* the birds' sprite banks: a sum over the rectangles (w, h, dx, dy) of frames 3, 6, 7 and 8, as the pigs'; 0 = neither, else
   the kind and 1 */
int port_birds3d_is(const unsigned char *bank)
{
    static const u8 at[4] = { 3, 6, 7, 8 };
    u32 h = 0;
    int frames = bank ? (u16)rd16(bank + 2) >> 2 : 0;
    if (frames != 83 && frames != 117) return 0;
    for (int k = 0; k < 4; k++) {
        int n = rd16(bank + 4 * at[k]);
        const u8 *q = bank + (u16)rd16(bank + 4 * at[k] + 2);
        for (int i = 0; i < n && i < 30; i++, q += 16) h = (((h * 31 + q[10]) * 31 + q[11]) * 31 + q[14]) * 31 + q[15];
    }
    return frames == 83 && h == 0xBF3DAA7D ? 1 + RED_BIRD : frames == 117 && h == 0xDCB720DD ? 1 + BLUE_BIRD : 0;
}

/* a turn between two */
static void blend(float *o, const float *p, const float *q, float t)
{
    float side = p[0] * q[0] + p[1] * q[1] + p[2] * q[2] + p[3] * q[3] < 0 ? -t : t, len = 0;
    for (int k = 0; k < 4; k++) {
        o[k] = p[k] * (1 - t) + q[k] * side;
        len += o[k] * o[k];
    }
    len = len > 0 ? 1 / port_t3d_root(len) : 1;
    for (int k = 0; k < 4; k++) o[k] *= len;
}

static void mix(Pose *o, const Pose *a, const Pose *b, float t)
{
    for (int k = 0; k < 3; k++) o->root[k] = a->root[k] + (b->root[k] - a->root[k]) * t;
    for (int i = 0; i < PARTS; i++) {
        float r[4];                                /* o may be a or b */
        blend(r, a->rot[i], b->rot[i], t);
        memcpy(o->rot[i], r, sizeof r);
    }
}

/* the pose `k` (in tenths) of a line's round */
static void posed(Pose *o, const Line *l, float k)
{
    float at = k / 10;
    while (at < 0) at += l->n;
    while (at >= l->n) at -= l->n;
    int a = (int)at;
    mix(o, &poses[l->first + a], &poses[l->first + (a + 1) % l->n], at - (float)a);
}

/* between two lines */
static void between(Pose *o, float *v, const Line *a, const Line *b, float t)
{
    float ka = a->v[K], kb = b->v[K];
    for (int i = 0; i < NUMBERS; i++) v[i] = (float)a->v[i] + (float)(b->v[i] - a->v[i]) * t;
    if (a->first == b->first) {                    /* on round, never back by more than half of it */
        if (kb < ka - a->n * 5) kb += a->n * 10;
        posed(o, a, ka + (kb - ka) * t);
    } else {
        Pose p, q;
        posed(&p, a, ka);
        posed(&q, b, kb);
        mix(o, &p, &q, t);
    }
}

#define SPREAD 3                /* the pose with the wings held out level */
static const float SCALE[KINDS] = { 0.25f, 0.125f };     /* pixels per unit of the second game's: the sprites' sizes */
#define FAR_AWAY 1500.0f        /* the eye's distance, for a little perspective within the figure */
#define BIRDS 16
static struct Bird {
    const void *o;
    const Line *line, *last;                       /* the drawing it is in and the one before, of the same script */
    int shown;
    float blend, place, ang, yaw, v[NUMBERS], v0[NUMBERS];
    Pose now, from;
} birds[BIRDS];

static int nearer(const void *a, const void *b)
{
    float d = ((const PortT3dTri *)b)->z - ((const PortT3dTri *)a)->z;
    return d < 0 ? -1 : d > 0;
}

/* a turn of `angle` degrees about the axis `a`, by itself */
static void about(float (*o)[3], int a, float angle)
{
    float e[3] = { 0, 0, 0 };
    e[a] = angle * 4096 / 360;
    port_t3d_euler(o, e);
}

static void figure(const Kind *b, const Pose *p, const float *v, float yaw, int mirror, int sits, float (*rot)[3][3], float (*pos)[3])
{
    float base[3][3], lean[3][3], legs[3][3];
    about(base, 1, yaw);
    about(lean, 2, v[LEAN]);
    port_t3d_mul(base, base, lean);
    for (int i = 0; i < PARTS; i++) {
        int up = b->tree[i][0];
        float r[3][3], e[3][3];
        float lift = i >= WING_A && (i < WING_B ? mirror : !mirror) ? v[LIFT] / 100 : 0;    /* of the wing on the side it faces */
        if (lift > 0) {                            /* held out, as in the pose with both spread */
            float q[4];
            blend(q, p->rot[i], poses[SPREAD].rot[i], lift);
            port_t3d_matrix(r, q);
        } else if (i == BEAK && v[JAW] < 0) {      /* shut, as in the pose with both wings up */
            float q[4];
            blend(q, p->rot[i], poses[0].rot[i], v[JAW] < -100 ? 1 : v[JAW] / -100);
            port_t3d_matrix(r, q);
        } else port_t3d_matrix(r, p->rot[i]);
        if (i == NECK || i == HEAD) {
            about(e, 2, v[i == NECK ? BOW : NOD]);
            port_t3d_mul(r, r, e);
        }
        if (i == BEAK && v[JAW] > 0) {
            about(e, 2, v[JAW]);
            port_t3d_mul(r, r, e);
        }
        if (i == LEGS && sits) {                   /* the legs upright under a body that leans */
            about(e, 2, -v[LEAN]);
            port_t3d_mul(r, e, r);
        }
        if (v[TUCK] && (i == LEGS || i == TAIL || i == TAIL + 1)) {      /* the legs and the tail drawn up in front */
            about(e, 2, i == LEGS ? v[TUCK] / 2 : v[TUCK]);
            port_t3d_mul(r, e, r);
        }
        if (i >= WING_A) {                         /* the wings let down along the sides, smaller for being folded */
            float down = v[FOLD] * (1 - lift), elbow = down * (b == &kinds[BLUE_BIRD] ? 1 : 0.7f);
            if ((i & 3) == 0) {
                float small = 1 - down * 0.0028f;
                about(e, 0, i < WING_B ? down : -down);
                port_t3d_mul(r, e, r);
                about(e, 2, v[BACK]);        /* and swung back */
                port_t3d_mul(r, e, r);
                for (int a = 0; a < 3; a++) for (int k = 0; k < 3; k++) r[a][k] *= small;
            } else if ((i & 3) == 1) {
                about(e, 0, i < WING_B ? -elbow : elbow);
                port_t3d_mul(r, e, r);
            }
        }
        port_t3d_mul(rot[i], up < 0 ? base : rot[up], r);
        if (i == NECK || i == HEAD) {              /* the neck and the head share the look */
            about(e, 1, v[LOOK] / 2);
            port_t3d_mul(rot[i], e, rot[i]);
        }
        if (i == LEGS) memcpy(legs, rot[i], sizeof legs);
        if (i == LEGS) for (int a = 0; a < 3; a++) rot[i][a][1] *= 1 - v[SQUAT] / 100;      /* sitting, the legs are in the plumage */
        if (i == FEET) port_t3d_mul(rot[i], legs, r);
        for (int a = 0; a < 3; a++) {
            const float *q = up < 0 ? base[a] : rot[up][a];
            pos[i][a] = q[0] * b->tree[i][1] + q[1] * b->tree[i][2] + q[2] * b->tree[i][3]
                        + (up < 0 ? q[0] * p->root[0] + q[1] * p->root[1] + q[2] * p->root[2] : pos[up][a]);
        }
    }
}

/* the sprite drawers' first step (runtime/pigs3d.c port_pigs3d_draw): 1 = the model stands in for this sprite */
int port_birds3d_draw(void *obj, int xy, int z, int size)
{
    const u8 *o = obj, *bank = *(const u8 *const *)(o + 0x3c);
    const short *step = *(const short *const *)(o + 0x24);
    const Line *line, *next;
    struct Bird *s = 0;
    int kind = port_birds3d_path && state >= 0 ? port_birds3d_is(bank) - 1 : -1;
    if (kind < 0 || !(line = line_of(kind, step[0]))) return 0;
    const Kind *b = &kinds[kind];
    if (!state && (state = load()) < 0) return 0;
    if (!pool && !(pool = calloc(LISTS * PORT_BIRD_TRIS, sizeof *pool))) return 0;

    /* this bird's own record */
    for (int i = 0; i < BIRDS; i++) {
        if (birds[i].o == obj) {
            s = &birds[i];
            break;
        }
        if (!s || birds[i].shown < s->shown) s = &birds[i];
    }
    int fresh = s->o != obj || port_frame - s->shown > 10 || port_frame < s->shown;
    if (fresh) {
        memset(s, 0, sizeof *s);
        s->o = obj;
        s->blend = 1;
    }
    if (s->line != line) {
        s->last = s->line && s->line->script == line->script ? s->line : line;
        if (s->line && s->line->script != line->script) {      /* another script: over to it in a few pictures */
            s->from = s->now;
            memcpy(s->v0, s->v, sizeof s->v0);
            s->blend = 0;
        }
        s->line = line;
    }

    /* the script: the next drawing and how far through this one it is; a long one is held in the middle */
    int dur = (u16)step[3] & 0x3FFF, left = *(const short *)(o + 0x2c) & 0x3FFF, half = dur > 8 ? 4 : (dur + 1) / 2;
    next = (u16)step[3] & 0x8000 ? line : line_of(kind, (u16)step[3] & 0x4000 ? **(const short *const *)(step + 4) : step[4]);
    if (!next || next->script != line->script) next = line;
    Pose want;
    float v[NUMBERS], rot[PARTS][3][3], pos[PARTS][3], place;
    if (dur - left < half) between(&want, v, s->last, line, 0.5f + 0.5f * (float)(dur - left) / (float)half);
    else between(&want, v, line, next, left < half ? 0.5f * (float)(half - left) / (float)half : 0);
    place = line->place;
    if (s->blend < 1) {
        s->blend += 0.17f;
        if (s->blend > 1) s->blend = 1;
        mix(&want, &s->from, &want, s->blend);
        for (int i = YAW; i < NUMBERS; i++) if (i < X) v[i] = s->v0[i] + (v[i] - s->v0[i]) * s->blend;
    }
    s->now = want;
    memcpy(s->v, v, sizeof v);

    /* the way it faces: the sprites look left; a turn goes past the screen side */
    int mirror = o[0x2e] & 1;
    float yaw = mirror ? 180 - v[YAW] : v[YAW];
    if (mirror) v[LOOK] = -v[LOOK];
    s->yaw = fresh ? yaw : s->yaw + (yaw - s->yaw) * 0.3f;
    figure(b, &want, v, s->yaw, mirror, line->place == FOOT, rot, pos);

    /* in its place: the eyes or the feet where the sprite's are */
    float scale = SCALE[kind] * (float)size / 4096.0f, at[2][2], sole = -1e9f, side = mirror ? 1 : -1;
    for (int a = 0; a < 2; a++) at[EYE][a] = (pos[HEAD][a] + rot[HEAD][a][0] * b->eyes[0] + rot[HEAD][a][1] * b->eyes[1] + rot[HEAD][a][2] * b->eyes[2]) * scale;
    float fx = 0, fn = 0;
    for (int f = 0; f < b->faces[FEET]; f++)
        for (int j = 0; j < b->mesh[FEET][f].n; j++, fn++) {
            const short *c = b->mesh[FEET][f].v[j];
            float y = rot[FEET][1][0] * c[0] + rot[FEET][1][1] * c[1] + rot[FEET][1][2] * c[2] + pos[FEET][1];
            fx += rot[FEET][0][0] * c[0] + rot[FEET][0][1] * c[1] + rot[FEET][0][2] * c[2] + pos[FEET][0];
            if (y > sole) sole = y;
        }
    at[FOOT][0] = fx / fn * scale;
    at[FOOT][1] = sole * scale;
    float unit = (float)size / 4096.0f, off[2] = { side * v[X] * unit, v[Y] * unit };
    s->place = fresh ? place : s->place + (place - s->place) * 0.3f;
    for (int a = 0; a < 2; a++) off[a] -= at[EYE][a] + (at[FOOT][a] - at[EYE][a]) * s->place;

    PortT3dTri *t = pool + turn * PORT_BIRD_TRIS;
    int count = 0;
    for (int i = 0; i < PARTS; i++) {
        int part = i == HEAD && line->script == CAUGHT ? SHUT : i;      /* bitten, its eyes are shut */
        for (int f = 0; f < b->faces[part]; f++) {
            const PortT3dFace *c = &b->mesh[part][f];
            float p[4][3];
            for (int j = 0; j < c->n; j++) {
                for (int k = 0; k < 3; k++) p[j][k] = rot[i][k][0] * c->v[j][0] + rot[i][k][1] * c->v[j][1] + rot[i][k][2] * c->v[j][2] + pos[i][k];
                float k = scale * FAR_AWAY / (FAR_AWAY + p[j][2]);
                p[j][0] *= k;
                p[j][1] *= k;
            }
            for (int h = 0; h < c->n - 2 && count < PORT_BIRD_TRIS; h++) {
                static const u8 half2[2][3] = { { 0, 1, 2 }, { 1, 3, 2 } };
                const u8 *e = half2[h];
                float *A = p[e[0]], *B = p[e[1]], *C = p[e[2]];
                if ((B[0] - A[0]) * (C[1] - A[1]) - (B[1] - A[1]) * (C[0] - A[0]) <= 0) continue;
                PortT3dTri *r = &t[count++];
                r->z = (A[2] + B[2] + C[2]) / 3;
                r->clut = c->clut;
                for (int j = 0; j < 3; j++) {
                    r->x[j] = p[e[j]][0];
                    r->y[j] = p[e[j]][1];
                    for (int k = 0; k < 3; k++) {              /* the first game's light: less dark under the figure */
                        int l = kind == BLUE_BIRD ? 84 + (c->c[e[j]][k] * 3 >> 3) : 44 + (c->c[e[j]][k] * 3 >> 2);
                        if (kind == BLUE_BIRD && l > 140) l = 140;      /* its yellows are flat, and no lighter than its palette */
                        r->rgb[j][k] = (u8)(l > 255 ? 255 : l);
                    }
                    memcpy(r->uv[j], c->uv[e[j]], 2);
                }
            }
        }
    }
    qsort(t, (size_t)count, sizeof *t, nearer);
    s->shown = port_frame;

    /* the sprite's own turn: the same formula as its corners */
    float ang = (float)(*(const int *)(o + 0x8c) & 255) * 16, sn = port_t3d_sine(ang), cs = port_t3d_sine(ang + 1024);
    int sx = (short)xy, sy = xy >> 16, by = (int)(ang - s->ang) & 4095, spun = fresh || (by > 400 && by < 4096 - 400);
    s->ang = ang;
    for (int i = 0; i < count; i++)
        for (int j = 0; j < 3; j++) {
            float x = t[i].x[j] + off[0], y = t[i].y[j] + off[1];
            t[i].x[j] = (float)sx + x * cs + y * sn;
            t[i].y[j] = (float)sy - x * sn + y * cs;
        }
    if (getenv("PORT_PIG_LOG")) port_printf("BIRD %d: %p flag %d frame %d at %d,%d size %d turn %d\n", port_frame, obj, o[0x2e], step[0], sx, sy, size, *(const int *)(o + 0x8c) & 255);

    /* the marker, where the sprite's parts go (runtime/tomba3d.c) */
    int slot = ((signed char)o[0x0f] + (o[0x0b] ? 0 : z)) << 2;
    if (slot < 0) slot = 0;
    u32 *ot = (u32 *)(CURRENT_OT + 0x10 + slot), *w = NEXT_PRIM;
    if ((unsigned)((char *)ot - CURRENT_OT) >= 0xca0) return 1;
    list[turn].n = count;
    list[turn].spun = (u8)spun;
    list[turn].kind = (u8)kind;
    list[turn].clut = o[0x0d] & 1 ? *(const u16 *)(o + 8) : (u16)rd16(bank + (u16)rd16(bank + 4 * step[0] + 2) + 2);
    w[0] = *ot | 0x02000000u;
    w[1] = PORT_BIRD_MARK;
    w[2] = (u32)turn;
    *ot = (u32)(uintptr_t)w;
    NEXT_PRIM = w + 3;
    turn = (turn + 1) % LISTS;
    return 1;
}
