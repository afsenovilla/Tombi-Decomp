/* --tomba3d's weapons: the flail, the Grapple and the GrappleJack as Tombi! 2's polygon models in the place of the sprite
   drawWeaponObject turns about.  (The first game's three boomerangs are polygon models already and stay as they are.)

   The models come from the resident set of the player's own Tombi! 2 disc, group 1 of CD/TOMBA2.IDX (single parts,
   f_InitializeWeaponAttackActorModel's table):
     - 13, its Grapple: the hook;
     - 21, its Doka Pin, a spiked ball with a point: the GrappleJack, with the point turned back and shortened to be
       the claws the sprite trails; cut shorter still, the flail, which is a sprite in the second game too.
   The cord from the hand to the weapon is a tube made here, taut, waving or in loose curls as the sprite's three drawings.

   The game goes on as ever: drawWeaponObject works out its corners and leaves them unlinked (port/fixes.txt), and a marker
   packet takes the weapon's place in the ordering table.  The triangles are made when the list is drawn
   (port_weapon3d_list): the weapon is drawn before Tomba is, and the cord starts at his model's hand. */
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

static u32 rd32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }

enum { FLAIL, GRAPPLE, JACK, KINDS };           /* the order of the game's three weapon sprites */
#define HOOK_MODEL 13
#define PIN_MODEL 21
#define POINT 159               /* the tip of the pin's point, and where the flail and the GrappleJack have it */
static const short TIP[] = { 104, 0, 122 };
/* the ends of the pin's six spikes stand out this much more: at the sprites' size they would not show */
#define SPIKE 1.05f
static int spike(const short *v)
{
    int x = v[0] - 38;
    return x * x + v[1] * v[1] + v[2] * v[2] > 57 * 57 && v[0] < 100;
}

/* the palettes: the second game's of each kind of face, and the colours of the first game's sprite it is painted with,
   from the darkest entry to the lightest */
#define SHADES 5
static const struct { u8 kind; u16 clut; u8 to[SHADES][3]; } PAINT[] = {
    { FLAIL, 0x249E, { { 72, 72, 80 }, { 136, 136, 144 }, { 176, 176, 180 }, { 216, 216, 220 }, { 248, 248, 248 } } },
    { FLAIL, 0x245E, { { 104, 104, 108 }, { 144, 144, 148 }, { 184, 184, 188 }, { 216, 216, 216 }, { 248, 248, 248 } } },
    { GRAPPLE, 0x68DF, { { 24, 104, 176 }, { 32, 136, 216 }, { 72, 168, 248 }, { 144, 200, 248 }, { 224, 240, 248 } } },
    { JACK, 0x249E, { { 176, 8, 0 }, { 208, 16, 0 }, { 240, 24, 0 }, { 248, 40, 8 }, { 248, 200, 112 } } },
    { JACK, 0x245E, { { 120, 64, 16 }, { 152, 112, 40 }, { 184, 152, 64 }, { 216, 200, 88 }, { 248, 248, 152 } } },
    { JACK, 0x241E, { { 120, 64, 16 }, { 152, 112, 40 }, { 200, 168, 72 }, { 224, 208, 96 }, { 248, 248, 168 } } } };
#define PAINTS (int)(sizeof PAINT / sizeof PAINT[0])

/* the texture: pieces of the second game's pages (texels), side by side; under them a row for each palette and the cord's */
static const struct { short page, u, v, w, h, to; } PIECE[] = {
    { 0x17, 168, 136, 32, 16, 0 }, { 5, 0, 240, 32, 16, 32 }, { 5, 236, 56, 20, 8, 64 }, { 5, 236, 184, 20, 24, 84 } };
#define PIECES (int)(sizeof PIECE / sizeof PIECE[0])
#define ROWS (PORT_WPN_H - PAINTS - 1)
#define CORD_U 104              /* a texel of the cord's colour */
static const u8 CORD[3] = { 200, 200, 200 };

static PortT3dFace *face[KINDS];
static int face_n[KINDS], state;                /* state: 0 not tried, 1 ready, -1 no */
static u16 tex[PORT_WPN_H][PORT_T3D_W];
/* the size: pixels to a unit, so that each is as big as its sprite, and the point it turns about */
static const float SIZE[KINDS] = { 0.165f, 0.165f, 0.17f }, MIDDLE[KINDS] = { 38, 55, 44 },
                   WIDE[KINDS] = { 1, 1.45f, 1 };       /* (the hook is thicker, as the sprite's) */

static u16 rgb15(const u8 *c) { return (u16)(c[0] >> 3 | c[1] >> 3 << 5 | c[2] >> 3 << 10); }

/* a spike of the pin is one flat blade given twice, for its two sides, and is lost to sight from its edge: every second one is
   turned a quarter round the spike, so that the two cross */
static float root(float a);
static void cross(PortT3dFace *f)
{
    int t = spike(f->v[0]) ? 0 : spike(f->v[1]) ? 1 : 2;
    short *b = f->v[(t + 1) % 3], *c = f->v[(t + 2) % 3];
    float a[3], h[3], m[3], l;
    for (int e = 0; e < 3; e++) {
        m[e] = (float)(b[e] + c[e]) / 2;
        h[e] = (float)(b[e] - c[e]) / 2;
        a[e] = (float)f->v[t][e] - m[e];
    }
    l = root(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
    for (int e = 0; e < 3; e++) {
        int i = (e + 1) % 3, j = (e + 2) % 3;
        float q = l > 0 ? (a[i] * h[j] - a[j] * h[i]) / l : 0;
        b[e] = (short)(m[e] + q);
        c[e] = (short)(m[e] - q);
    }
}

/* a model's faces, with their texels and palettes in `tex` */
static int take(const u8 *m, u32 size, int i, int kind)
{
    int n = port_t3d_part(m, size, i, &face[kind]);
    if (n < 1) return 0;
    int blade = 0;
    face_n[kind] = n;
    for (int k = 0; k < n; k++) {
        PortT3dFace *f = &face[kind][k];
        int row = 0;
        if (f->clut == 0x245E && f->n == 3 && ++blade % 2 == 0) cross(f);
        u16 id = kind == FLAIL && f->clut == 0x241E ? 0x249E : f->clut;         /* (where the point was) */
        while (row < PAINTS && !(PAINT[row].kind == kind && PAINT[row].clut == id)) row++;
        if (row == PAINTS) return 0;
        for (int j = 0; j < f->n; j++) {
            int a = 0, u = f->uv[j][0], v = f->uv[j][1];
            while (a < PIECES && !(PIECE[a].page == (f->page & 31) && u >= PIECE[a].u && u < PIECE[a].u + PIECE[a].w
                                   && v >= PIECE[a].v && v < PIECE[a].v + PIECE[a].h)) a++;
            if (a == PIECES) return 0;
            f->uv[j][0] = (u8)(u - PIECE[a].u + PIECE[a].to);
            f->uv[j][1] = (u8)(v - PIECE[a].v);
            if (id != f->clut) f->uv[j][0] = 90, f->uv[j][1] = 14;              /* (the ball's plain part) */
            if (kind != GRAPPLE && f->v[j][0] == POINT) f->v[j][0] = TIP[kind];
            else if (kind != GRAPPLE && spike(f->v[j]))
                for (int e = 0; e < 3; e++) f->v[j][e] = (short)((float)(f->v[j][e] - (e ? 0 : 38)) * SPIKE + (e ? 0 : 38));
        }
        f->clut = (u16)(ROWS + row);
    }
    return 1;
}

static void paint(u16 (*v)[1024])
{
    for (int i = 0; i < PIECES; i++)
        for (int j = 0; j < PIECE[i].h; j++)
            memcpy(&tex[j][PIECE[i].to / 4], &v[(PIECE[i].page >> 4 & 1) * 256 + PIECE[i].v + j][(PIECE[i].page & 15) * 64 + PIECE[i].u / 4],
                   (size_t)PIECE[i].w / 2);
    for (int i = 0; i < PAINTS; i++) {
        const u16 *p = &v[PAINT[i].clut >> 6 & 511][(PAINT[i].clut & 63) * 16];
        int y[16], lo = 999, hi = 0;
        for (int k = 0; k < 16; k++) {
            y[k] = (p[k] & 31) * 77 + (p[k] >> 5 & 31) * 150 + (p[k] >> 10 & 31) * 29;
            y[k] >>= 5;
            if (y[k] < lo) lo = y[k];
            if (y[k] > hi) hi = y[k];
        }
        for (int k = 0; k < 16; k++) {
            int at = (y[k] - lo) * ((SHADES - 1) * 256 - 1) / (hi > lo ? hi - lo : 1);
            const u8 *a = PAINT[i].to[at >> 8], *b = PAINT[i].to[(at >> 8) + 1];
            u8 c[3];
            for (int e = 0; e < 3; e++) c[e] = (u8)(a[e] + ((b[e] - a[e]) * (at & 255) >> 8));
            tex[ROWS + i][k] = rgb15(c);
        }
    }
    for (int k = 0; k < 16; k++) tex[PORT_WPN_H - 1][k] = rgb15(CORD);
}

static int load(const char *disc)
{
    static u16 v[512][1024];
    u32 is = 0, ds = 0, gs = 0, at = 0, end = 0;
    u8 *ix = port_t3d_file(disc, "CD", "TOMBA2.IDX", &is), *d = port_t3d_file(disc, "CD", "TOMBA2.DAT", &ds),
       *g = port_t3d_file(disc, "CD", "TOMBA2.IMG", &gs);
    int ok = 0;
    if (ix && d && g && is >= 4096) {
        const u8 *w = ix + 2048;
        for (u32 i = 0; i < rd32(w + 16) && i < 58; i++) {
            u32 e = rd32(w + 20 + 4 * i);
            if (e >> 24 == 1) at = rd32(w + 8) + (e & 0xFFFFFF);
            if (e >> 24 == 2) end = rd32(w + 8) + (e & 0xFFFFFF);
        }
        ok = at && at < end && end <= ds && rd32(w) < rd32(w + 4) && rd32(w + 4) <= gs
             && take(d + at, end - at, PIN_MODEL, FLAIL) && take(d + at, end - at, HOOK_MODEL, GRAPPLE)
             && take(d + at, end - at, PIN_MODEL, JACK) && port_t3d_images(g + rd32(w), rd32(w + 4) - rd32(w), v);
    }
    if (ok) paint(v);
    free(ix);
    free(d);
    free(g);
    port_printf("[port2] weapons3d: %s\n", ok ? "Tombi! 2's hook and pin read" : "not found on that disc; the sprites stay");
    return ok ? 1 : -1;
}
static int ready(void)
{
    const char *disc = port_tomba3d_disc();
    if (!disc) return 0;
    if (!state) state = load(disc);
    return state > 0;
}

/* ------------------------------------------------------------------ one frame */
#define LISTS 4                 /* as tomba3d.c's */
typedef struct { int kind, x, y, ang, slack, cord, hx, hy, frame, spun, made; } Shot;
static Shot shot[LISTS], next;
static PortT3dTri tris[LISTS][PORT_WPN_TRIS];
static int tri_n[LISTS], turn, last_ang, last_frame = -100;

/* the cord: from the hand the game counts on (x, y).  slack: 0 taut, 1 a wave, 2 loose curls, as its three drawings */
int port_weapon3d_cord(int x, int y, int slack)
{
    if (!ready()) return 0;
    next.cord = 1;
    next.hx = x;
    next.hy = y;
    next.slack = slack;
    next.frame = port_frame;
    return 1;
}

/* the end of drawWeaponObject: the weapon's place on the screen, where it points (256 to the turn, anticlockwise from the right) */
int port_weapon3d_head(int type, int x, int y, int ang, int depth, int semi)
{
    if (!ready() || semi || (type != 0 && type != 8 && type != 9)) return 0;
    Shot *s = &shot[turn];
    if (next.frame != port_frame) next.cord = 0;
    *s = next;
    next.cord = 0;
    s->kind = type == 0 ? FLAIL : type == 8 ? GRAPPLE : JACK;
    s->x = x;
    s->y = y;
    s->ang = ang & 255;
    s->frame = port_frame;
    s->made = 0;
    int by = (s->ang - last_ang) & 255;
    s->spun = port_frame - last_frame > 2 || (by > 40 && by < 216);         /* (not blended across a half turn) */
    last_ang = s->ang;
    last_frame = port_frame;

    int at = depth << 2;
    if (at < 0) at = 0;
    u32 *ot = (u32 *)(CURRENT_OT + 0x10 + at), *k = NEXT_PRIM;
    if ((unsigned)((char *)ot - CURRENT_OT) >= 0xca0) return 1;
    k[0] = *ot | 0x02000000u;
    k[1] = PORT_WPN_MARK;
    k[2] = (u32)turn;
    *ot = (u32)(uintptr_t)k;
    NEXT_PRIM = k + 3;
    turn = (turn + 1) % LISTS;
    return 1;
}

static float root(float a)
{
    union { float f; u32 i; } u = { a };
    if (a <= 0) return 0;
    u.i = (u.i >> 1) + 0x1FBD1DF5;
    for (int k = 0; k < 3; k++) u.f = (u.f + a / u.f) / 2;
    return u.f;
}
/* how light a side is that looks to (x, y, z): from above, the left and the front; of 128 */
static u8 light(const float *n)
{
    float l = root(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
    float k = l > 0 ? (-0.35f * n[0] - 0.70f * n[1] - 0.62f * n[2]) / l : 0;
    return (u8)(k > 0 ? 100 + 76 * k : 100 + 48 * k);
}
static void put(PortT3dTri *t, int j, const float *p, const float *side, int u, int v)
{
    t->x[j] = p[0];
    t->y[j] = p[1];
    memset(t->rgb[j], light(side), 3);
    t->uv[j][0] = (u8)u;
    t->uv[j][1] = (u8)v;
}
static int seen(const float *a, const float *b, const float *c)
{
    return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]) > 0;
}

static int weapon(PortT3dTri *t, const Shot *s)
{
    /* round its own length: the flail tumbles as its four drawings, the others turn slowly */
    float roll = (float)((s->kind == FLAIL ? 96 : 40) * (s->frame & 4095)), a = (float)(s->ang + (s->kind == JACK ? 128 : 0)) * 16, wide = SIZE[s->kind] * WIDE[s->kind],
          sn = port_t3d_sine(a), cs = port_t3d_sine(a + 1024), rs = port_t3d_sine(roll), rc = port_t3d_sine(roll + 1024);
    int n = 0;
    for (int i = 0; i < face_n[s->kind]; i++) {
        const PortT3dFace *f = &face[s->kind][i];
        float p[4][3], side[4][3];
        for (int j = 0; j < f->n; j++) {
            float x = ((float)f->v[j][0] - MIDDLE[s->kind]) * SIZE[s->kind], y = (float)f->v[j][1] * wide,
                  z = (float)f->v[j][2] * wide, v;
            if (s->kind == FLAIL) {                     /* askew: its spikes are flat, some would only show their edge */
                v = x * 0.79f - z * 0.61f;
                z = x * 0.61f + z * 0.79f;
                x = v;
            }
            v = y * rc - z * rs;
            side[j][0] = x * cs + v * sn;
            side[j][1] = v * cs - x * sn;
            side[j][2] = y * rs + z * rc;
            p[j][0] = (float)s->x + side[j][0];
            p[j][1] = (float)s->y + side[j][1];
            p[j][2] = side[j][2];
        }
        int blade = s->kind != GRAPPLE && PAINT[f->clut - ROWS].clut == 0x245E;         /* (a spike) */
        if (s->kind == FLAIL && !blade) {               /* every side of the flail has its own light: it is rough iron */
            float d[2][3], m[3];
            for (int e = 0; e < 3; e++) d[0][e] = side[1][e] - side[0][e], d[1][e] = side[2][e] - side[0][e];
            m[0] = d[0][2] * d[1][1] - d[0][1] * d[1][2];
            m[1] = d[0][0] * d[1][2] - d[0][2] * d[1][0];
            m[2] = d[0][1] * d[1][0] - d[0][0] * d[1][1];
            for (int j = 0; j < f->n; j++) memcpy(side[j], m, sizeof m), side[j][2] *= 0.7f;
        }
        for (int h = 0; h < f->n - 2 && n < PORT_WPN_TRIS; h++) {
            static const u8 half[2][3] = { { 0, 1, 2 }, { 1, 3, 2 } };
            const u8 *q = half[h];
            int turned = !seen(p[q[0]], p[q[1]], p[q[2]]);      /* (the spikes are blades, seen from both) */
            if (turned && !blade) continue;
            t[n].z = (p[q[0]][2] + p[q[1]][2] + p[q[2]][2]) / 3;
            t[n].clut = f->clut;
            for (int j = 0; j < 3; j++) {
                int g = q[turned && j ? 3 - j : j];
                put(&t[n], j, p[g], side[g], f->uv[g][0], f->uv[g][1]);
            }
            n++;
        }
    }
    return n;
}

#define STEPS 48                /* of the cord's length */
#define SIDES 5
#define THICK 1.05f             /* half its thickness, pixels */
static int cord(PortT3dTri *t, const Shot *s, int room)
{
    static const float WAVE[3] = { 0, 1.6f, 3.2f }, TURNS[3] = { 0, 1.0f, 1.5f };
    float hx = (float)s->hx, hy = (float)s->hy, ring[2][SIDES][3], out[SIDES][3], from[3] = { 0, 0, 0 };
    int k = s->slack < 0 ? 0 : s->slack > 2 ? 2 : s->slack, n = 0;
    port_tomba3d_hand(&hx, &hy);
    float dx = (float)s->x - hx, dy = (float)s->y - hy, l = root(dx * dx + dy * dy);
    if (l < 1) return 0;
    float ux = dx / l, uy = dy / l;
    for (int i = 0; i <= STEPS; i++) {
        float at = (float)i / STEPS, big = WAVE[k] * port_t3d_sine(at * 2048), w = at * 4096 * TURNS[k],
              a = big * port_t3d_sine(w), z = big * port_t3d_sine(w + 1024);
        float to = l * at;
        if (k == 2 && l > 16) {                                         /* the loose one lies in coils by the hand first */
            float c = at < 0.45f ? at / 0.45f : 1, q = c * 4096 * 3, r = 2.8f * port_t3d_sine(c * 2048);
            w = (at - 0.45f) / 0.55f;
            to = 9 * c + r * port_t3d_sine(q) + (w > 0 ? (l - 9) * w : 0);
            a = w > 0 ? WAVE[2] * port_t3d_sine(w * 2048) * port_t3d_sine(w * 4096 * TURNS[2]) : r * port_t3d_sine(q + 1024);
            z = 0;
        }
        float mid[3] = { hx + ux * to - uy * a, hy + uy * to + ux * a, z };
        float d[3] = { i ? mid[0] - from[0] : ux, i ? mid[1] - from[1] : uy, i ? mid[2] - from[2] : 0 };
        float dl = root(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]), fl;
        for (int e = 0; e < 3; e++) d[e] /= dl > 0 ? dl : 1;
        /* two directions across it */
        float c1[3] = { -d[1], d[0], 0 }, c2[3];
        fl = root(c1[0] * c1[0] + c1[1] * c1[1]);
        if (fl < 0.05f) c1[0] = -uy, c1[1] = ux, fl = 1;
        c1[0] /= fl;
        c1[1] /= fl;
        c2[0] = d[1] * c1[2] - d[2] * c1[1];
        c2[1] = d[2] * c1[0] - d[0] * c1[2];
        c2[2] = d[0] * c1[1] - d[1] * c1[0];
        for (int j = 0; j < SIDES; j++) {
            float r = (float)j * 4096 / SIDES, c = port_t3d_sine(r + 1024), e = port_t3d_sine(r);
            for (int q = 0; q < 3; q++) {
                out[j][q] = c1[q] * c + c2[q] * e;
                ring[i & 1][j][q] = mid[q] + out[j][q] * THICK;
            }
        }
        for (int j = 0; j < SIDES && i; j++) {
            int j2 = (j + 1) % SIDES;
            const float *p[4] = { ring[~i & 1][j], ring[i & 1][j], ring[~i & 1][j2], ring[i & 1][j2] };
            static const u8 half[2][3] = { { 0, 1, 2 }, { 1, 3, 2 } };
            for (int h = 0; h < 2 && n < room; h++) {
                const u8 *q = half[h];
                int turned = seen(p[q[0]], p[q[1]], p[q[2]]);
                if (out[j][2] + out[j2][2] > 0) continue;               /* the far side */
                for (int c = 0; c < 3; c++) {
                    int g = q[turned || !c ? c : 3 - c];
                    put(&t[n], c, p[g], out[g & 2 ? j2 : j], CORD_U, 0);
                }
                t[n].z = 100 + (p[0][2] + p[3][2]) / 2;                 /* behind the weapon it holds */
                t[n].clut = PORT_WPN_H - 1;
                n++;
            }
        }
        memcpy(from, mid, sizeof from);
    }
    return n;
}

static int nearer(const void *a, const void *b)
{
    float d = ((const PortT3dTri *)b)->z - ((const PortT3dTri *)a)->z;
    return d < 0 ? -1 : d > 0;
}

const PortT3dTri *port_weapon3d_list(unsigned i, int *n, const unsigned short **t)
{
    if (i >= LISTS) return 0;
    if (!shot[i].made) {
        shot[i].made = 1;
        int k = weapon(tris[i], &shot[i]);
        if (shot[i].cord) k += cord(tris[i] + k, &shot[i], PORT_WPN_TRIS - k);
        qsort(tris[i], (size_t)k, sizeof tris[i][0], nearer);
        tri_n[i] = k;
    }
    *n = tri_n[i];
    *t = &tex[0][0];
    return tris[i];
}
int port_weapon3d_spun(unsigned i) { return i < LISTS && shot[i].spun; }
