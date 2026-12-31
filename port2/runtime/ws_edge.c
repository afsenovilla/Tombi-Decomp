/* --widescreen: the ends of a room (docs/PORT.md "Widescreen", "Room ends").
 *
 * A side-scrolling room is one WMD model cut into 80-unit sectors (drawAreaModelList / drawModelUnlit); its artwork
 * stops where the 4:3 camera stops, so on a wide frame the strip past the first / last sector showed the clear
 * colour: the ground, the steps and the tree line just ended in mid-air.
 *
 * This builds, once per room model and end, one extra sector in the model's own format and adds it to the game's draw
 * list while the end sectors are listed (port_ws_area_model_link), so the game's own drawer, GTE and culls draw it.
 * The sector continues the model past its end: every free edge of the silhouette that faces outwards (a ground strip
 * where it starts, the riser of a step, a tree-line card) is extruded along X, keeping the height and depth of the
 * edge, its colours and its texture rows; along X the texture goes on at the polygon's own texel density and wraps
 * inside the tile the room uses for that material (the union of the U ranges its neighbours of the same page, palette
 * and rows cover: 58 texels per 64 units of grass, 64 per leaf card).  No picture is mirrored or stretched and nothing
 * is drawn that the model does not already draw elsewhere: it is the room's own tiling, carried on.
 *
 * What is extruded (so that houses, roofs and one-off props are left alone):
 *   - the edge is on the end's silhouette: nothing of the model lies further out at its depth and height;
 *   - the polygon does not face sideways (|n.x| not dominant);
 *   - it is a surface that goes on: a ground-like polygon (|n.y| >= 0.5) that starts a chain of three or more polygons
 *     joined edge to edge towards the inside, or a polygon whose texture rectangle another polygon of the model uses
 *     too (a tile).
 * Rooms are enabled per (area, section, end) after a look at the result: port_ws_edge 1 = that list, 2 = every room of
 * the block-list areas (--ws-edge all, for checking new rooms), 0 = off.  Off (and without --widescreen) nothing here
 * runs. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "port_runtime.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef short s16;
typedef int s32;

extern int port_ws_cull, port_verbose;

int port_ws_edge = 1;

typedef struct { s16 x, y, z; u8 u, v; } Vx;
typedef struct {
    u16 clut, tpage;
    u8 cmd, nv, gour, pad;
    u32 col[4];
    Vx v[4];                              /* file order; x in end space (x' = s * x: the end is at min x') */
    s16 x0, x1, y0, y1, z0, z1;           /* the bounding box and the UV box */
    u8 u0, u1, v0, v1;
} Poly;

#define MAXP 12000
#define REACH 480                         /* how far in from the end a polygon may start and still be looked at */
#define PIECE 40                          /* longest piece (the GTE drops a polygon whose screen X overflows) */
#define MAXQ 1400                         /* quads per end */

static const u8 RING3[3] = {0, 1, 2}, RING4[4] = {0, 1, 3, 2};

/* every block of the model -> ps[] (x mirrored by s), with the boxes; the count, 0 for a prop, -1 when the model is
   not what this file expects */
static int parse(const u8 *tbl, Poly *ps, int s)
{
    int n = tbl[0], np = 0;
    const s32 *off = (const s32 *)(tbl + 4);
    if (n < 2) return 0;                                   /* a prop, not a room */
    for (int i = 0; i < n; i++) {
        const u8 *p = tbl + off[i];
        for (int group = 0; group < 4; group++) {   /* flat triangles, flat quads, gouraud triangles, gouraud quads */
            u32 count;
            memcpy(&count, p, 4);
            p += 4;
            int nv = (group & 1) ? 4 : 3, gour = group >= 2;
            if (count > 4000) return -1;
            for (u32 k = 0; k < count; k++) {
                if (np >= MAXP) return -1;
                Poly *q = &ps[np];
                memcpy(&q->clut, p, 2);
                memcpy(&q->tpage, p + 2, 2);
                memcpy(&q->col[0], p + 4, 4);
                q->cmd = p[7];
                q->nv = nv;
                q->gour = gour;
                if (((q->cmd & 8) != 0) != (nv == 4) || ((q->cmd & 0x10) != 0) != gour || (q->cmd & 0xE0) != 0x20)
                    return -1;
                p += 8;
                for (int j = 1; j < nv; j++) {
                    if (gour) {
                        memcpy(&q->col[j], p, 4);
                        p += 4;
                    } else q->col[j] = q->col[0];
                }
                q->x0 = q->y0 = q->z0 = 32767;
                q->x1 = q->y1 = q->z1 = -32768;
                q->u0 = q->v0 = 255;
                q->u1 = q->v1 = 0;
                for (int j = 0; j < nv; j++) {
                    Vx *v = &q->v[j];
                    memcpy(v, p, 8);
                    p += 8;
                    if (v->x < -16000 || v->x > 16000) return -1;
                    v->x = (s16)(s * v->x);
                    if (v->x < q->x0) q->x0 = v->x;
                    if (v->x > q->x1) q->x1 = v->x;
                    if (v->y < q->y0) q->y0 = v->y;
                    if (v->y > q->y1) q->y1 = v->y;
                    if (v->z < q->z0) q->z0 = v->z;
                    if (v->z > q->z1) q->z1 = v->z;
                    if (v->u < q->u0) q->u0 = v->u;
                    if (v->u > q->u1) q->u1 = v->u;
                    if (v->v < q->v0) q->v0 = v->v;
                    if (v->v > q->v1) q->v1 = v->v;
                }
                np++;
            }
        }
    }
    return np;
}

/* Tells whether two vertices are at the same place. */
static int same_pos(const Vx *a, const Vx *b) { return a->x == b->x && a->y == b->y && a->z == b->z; }
/* Tells whether a polygon has a vertex at that place. */
static int has_vertex(const Poly *q, const Vx *a)
{
    for (int j = 0; j < q->nv; j++)
        if (same_pos(&q->v[j], a)) return 1;
    return 0;
}

/* another polygon uses (at least half of) this one's texture rectangle: a tile of the room */
static int tex_reused(const Poly *ps, int np, const Poly *p)
{
    int area = (p->u1 - p->u0 + 1) * (p->v1 - p->v0 + 1);
    for (int i = 0; i < np; i++) {
        const Poly *q = &ps[i];
        if (q == p || q->tpage != p->tpage || q->clut != p->clut) continue;
        int w = (q->u1 < p->u1 ? q->u1 : p->u1) - (q->u0 > p->u0 ? q->u0 : p->u0) + 1;
        int h = (q->v1 < p->v1 ? q->v1 : p->v1) - (q->v0 > p->v0 ? q->v0 : p->v0) + 1;
        if (w > 0 && h > 0 && 2 * w * h >= area) return 1;
    }
    return 0;
}

/* polygons joined edge to edge from p towards the inside (its two innermost vertices shared), p included; up to 3 */
static int chain(const Poly *ps, int np, const Poly *p)
{
    int len = 1;
    while (len < 3) {
        const Vx *inner[2];
        int inner_n = 0;
        for (int j = 0; j < p->nv; j++)
            if (p->v[j].x >= p->x1 - 1) {
                if (inner_n < 2) inner[inner_n] = &p->v[j];
                inner_n++;
            }
        if (inner_n != 2) break;
        const Poly *next = 0;
        for (int i = 0; i < np && !next; i++) {
            const Poly *q = &ps[i];
            if (q != p && q->x1 > p->x1 && has_vertex(q, inner[0]) && has_vertex(q, inner[1])) next = q;
        }
        if (!next) break;
        p = next;
        len++;
    }
    return len;
}

/* the U range of the tile p's texture belongs to: the ranges of the polygons of its page, palette and rows, joined */
static void tile(const Poly *ps, int np, const Poly *p, int *t0, int *t1)
{
    int lo = p->u0, hi = p->u1, more = 1, vh = p->v1 - p->v0 + 1;
    while (more) {
        more = 0;
        for (int i = 0; i < np; i++) {
            const Poly *q = &ps[i];
            if (q->tpage != p->tpage || q->clut != p->clut) continue;
            int h = (q->v1 < p->v1 ? q->v1 : p->v1) - (q->v0 > p->v0 ? q->v0 : p->v0) + 1;
            /* (shares a texel column: 195..224 + 224..253) */
            if (2 * h < vh || q->u1 < lo || q->u0 > hi) continue;
            if (q->u0 < lo) {
                lo = q->u0;
                more = 1;
            }
            if (q->u1 > hi) {
                hi = q->u1;
                more = 1;
            }
        }
    }
    *t0 = lo;
    *t1 = hi;
}

typedef struct { u8 flat[40]; } FQ;
typedef struct { u8 g[52]; } GQ;
typedef struct { u8 t[40]; } TR;          /* a triangle packet: flat 32 bytes, shaded 40 */
#define MAXT 1000

/* A prop of the room stood again past its end: the polygons of the model inside a box (and on the given texture
   pages: its leaves and wood, not the ground or the fence under it) are copied, moved by (dx, dy, dz).  The first
   room: its big apple tree planted where the path ends on the left, so the way is visibly closed. */
static const struct {
    u8 area, section, end;
    s16 x0, x1, y1, z0, z1;
    u16 tp[2], clut;
    s16 dx, dy, dz, pad0, pad1;
    s16 tx, tz, slope;
} PROPS[] = {
    /* (clut: 0 = any; pad0..pad1: the strip widths, in px, it is used for)
       32:9: the whole tree, far enough out that its round crown stops at the pig house.
       (the stand of foreground trunks, the apple tree's 7eca and the hut tree's 7f0a, was dropped 2026-11-17: seen from
       the back lane they were trunks standing in mid-air; the fence below closes the way on its own) */
    {0, 0, 0, 150, 520, -50, -10, 200, {0x12, 0x0d}, 0,       -760,   8,   40, 200, 999},
    /* the fence (page 0xe, its level stretch x 96..192 at z 45): carried on to the left behind the pig house, and
       turned (tx, tz: x and z change per 256 units along the source x, from dx, dz at x0; slope: y change per 256
       units, to follow the ground) across the path where the room's wall stops the player (x about 10), from the
       house's corner diagonally down the front slope */
    {0, 0, 0,  96, 192, -20,  45,  45, {0x0e, 0x0e}, 0x7d0d,  -196, -19,    0,   1, 999, 0, 0, 0},
    {0, 0, 0,  96, 192, -20,  45,  45, {0x0e, 0x0e}, 0x7d0d,  -292, -19,    0,  60, 999, 0, 0, 0},
    {0, 0, 0,  96, 192, -20,  45,  45, {0x0e, 0x0e}, 0x7d0d,  -388, -19,    0, 200, 999, 0, 0, 0},
    {0, 0, 0,  96, 192, -20,  45,  45, {0x0e, 0x0e}, 0x7d0d,  -484, -19,    0, 200, 999, 0, 0, 0},
    {0, 0, 0,  96, 192, -20,  45,  45, {0x0e, 0x0e}, 0x7d0d,    -2, -19,   48,   1, 999,   18, -256, -30},
    /* Forest of 100 Flowers, right entrance (at a right end the box is in world x): the rock with the cave door (page
       0xe, x 4050..4305, its front at z 45) stood again to its right, front flush with front (216 units of front
       wall), so that the wall goes on where the 4:3 frame ended on it (the rock's entries follow the next comment) */
    /* a copy has no door: over the dark stone the door stands in (x 4171..4219, y -417..-353) goes the wall's quad
       left of it (x 4119..4171), 48 further and 3 nearer, once as it is and once 13 higher for the corner its slanted
       top leaves (listed before the rock: of two polygons at one depth the drawer shows the first on top) */
    {1, 1, 1, 4119, 4171, 0,  45,  56, {0x0e, 0x0e}, 0x780b,   264, -13,   -3,  60, 999, 0, 0, 0},
    {1, 1, 1, 4119, 4171, 0,  45,  56, {0x0e, 0x0e}, 0x780b,   264,   0,   -3,  60, 999, 0, 0, 0},
    {1, 1, 1, 4119, 4171, 0,  45,  56, {0x0e, 0x0e}, 0x780b,   480, -13,   -3, 200, 999, 0, 0, 0},
    {1, 1, 1, 4119, 4171, 0,  45,  56, {0x0e, 0x0e}, 0x780b,   480,   0,   -3, 200, 999, 0, 0, 0},
    {1, 1, 1, 4045, 4310, 0,  40, 400, {0x0e, 0x0e}, 0,        216,   0,    0,   1, 999, 0, 0, 0},
    {1, 1, 1, 4045, 4310, 0,  40, 400, {0x0e, 0x0e}, 0,        432,   0,    0, 100, 999, 0, 0, 0},
    /* the platform under it (the model ends at x 4347): its planks and its two fence rows (page 0x11, z -45 and 15)
       repeat every 64 units; the straw front (the bevel and the skirt's top, z -89..-45) is 43 wide at its front edge
       and is stood every 43, each copy lying over the slanted end of the one before */
    {1, 1, 1, 4283, 4347, 0, -45,  45, {0x0c, 0x0c}, 0x78c9,    64,   0,    0,   1, 999, 0, 0, 0},
    {1, 1, 1, 4283, 4347, 0, -45,  45, {0x0c, 0x0c}, 0x78c9,   128,   0,    0,  60, 999, 0, 0, 0},
    {1, 1, 1, 4283, 4347, 0, -45,  45, {0x0c, 0x0c}, 0x78c9,   192,   0,    0, 200, 999, 0, 0, 0},
    {1, 1, 1, 4283, 4347, 0, -45,  45, {0x0c, 0x0c}, 0x78c9,   256,   0,    0, 200, 999, 0, 0, 0},
    /* (the planks' back row again under the copies' wall, 30 deeper: the wall's foot stands 2 above the planks at
       x 4091..4123, and without the rock's own inside behind it the sky showed through that slit) */
    {1, 1, 1, 4283, 4347, 0,  15,  45, {0x0c, 0x0c}, 0x78c9,    24,   0,   30,   1, 999, 0, 0, 0},
    {1, 1, 1, 4283, 4347, 0,  15,  45, {0x0c, 0x0c}, 0x78c9,    88,   0,   30, 100, 999, 0, 0, 0},
    {1, 1, 1, 4283, 4347, 0,  15,  45, {0x0c, 0x0c}, 0x78c9,   152,   0,   30, 100, 999, 0, 0, 0},
    {1, 1, 1, 4283, 4347, 0,  15,  45, {0x0c, 0x0c}, 0x78c9,   216,   0,   30, 200, 999, 0, 0, 0},
    {1, 1, 1, 4283, 4347, 0,  15,  45, {0x0c, 0x0c}, 0x78c9,   280,   0,   30, 200, 999, 0, 0, 0},
    {1, 1, 1, 4283, 4347, 0, -45,  15, {0x11, 0x11}, 0x7dca,    64,   0,    0,   1, 999, 0, 0, 0},
    {1, 1, 1, 4283, 4347, 0, -45,  15, {0x11, 0x11}, 0x7dca,   128,   0,    0,  60, 999, 0, 0, 0},
    {1, 1, 1, 4283, 4347, 0, -45,  15, {0x11, 0x11}, 0x7dca,   192,   0,    0, 200, 999, 0, 0, 0},
    {1, 1, 1, 4283, 4347, 0, -45,  15, {0x11, 0x11}, 0x7dca,   256,   0,    0, 200, 999, 0, 0, 0},
    {1, 1, 1, 4283, 4347, 0, -89, -45, {0x0c, 0x0c}, 0x78c9,    43,   0,    0,   1, 999, 0, 0, 0},
    {1, 1, 1, 4283, 4347, 0, -89, -45, {0x0c, 0x0c}, 0x78c9,    86,   0,    0,   1, 999, 0, 0, 0},
    {1, 1, 1, 4283, 4347, 0, -89, -45, {0x0c, 0x0c}, 0x78c9,   129,   0,    0, 200, 999, 0, 0, 0},
    {1, 1, 1, 4283, 4347, 0, -89, -45, {0x0c, 0x0c}, 0x78c9,   172,   0,    0, 200, 999, 0, 0, 0},
    /* ... and the skirt's lower rows with the ground's front under them (z -100..-88), stood
       every 43 too */
    {1, 1, 1, 4294, 4347, 0, -100, -88, {0x0c, 0x0d}, 0,       43,  -2,    0,   1, 999, 0, 0, 0},
    {1, 1, 1, 4294, 4347, 0, -100, -88, {0x0c, 0x0d}, 0,       86,  -2,    0, 100, 999, 0, 0, 0},
    {1, 1, 1, 4294, 4347, 0, -100, -88, {0x0c, 0x0d}, 0,      129,  -2,    0, 200, 999, 0, 0, 0},
    {1, 1, 1, 4294, 4347, 0, -100, -88, {0x0c, 0x0d}, 0,      172,  -2,    0, 200, 999, 0, 0, 0},
    /* Forest of 100 Flowers, main room (and purified): the dark forest far behind (page 0xf, z 427..489) starts at
       x 1015, short of the cliff's edge, and sky showed between it and the first trees: its second panel once more
       before the first one */
    {1, 0, 0, 1100, 1215, 0, 485, 490, {0x0f, 0x0f}, 0x7c0f, -182,  36,    0,   1, 999, 0, 0, 0},
    {1, 0, 0, 1100, 1215, 0, 485, 490, {0x0f, 0x0f}, 0x7d0f, -175,  34,    0,   1, 999, 0, 0, 0},
    {1, 0, 0, 1105, 1215, 0, 425, 474, {0x0f, 0x0f}, 0x7d8f, -172,  34,    0,   1, 999, 0, 0, 0},
    /* Stormy Mountain (and purified): the front of the slope (the brown rock, page 0x10) is some 200 units high and ends
       there in a ragged edge; a frame wider than 4:3 shows more of the climb at once, and under the slope's far part, at
       the bottom right corner, the sky.  The rock stood twice more under itself, a little farther back
       (not the left corner of the second cliff, x 1400..1600: its copy came out over the dark side wall) */
    {3, 0, 0,  440, 1400, 0, -150, 0, {0x10, 0x10}, 0x794f, 0, 130,    8,  1, 999, 0, 0, 0},
    {3, 0, 0, 1600, 2990, 0, -150, 0, {0x10, 0x10}, 0x794f, 0, 130,    8,  1, 999, 0, 0, 0},
    {3, 0, 0,  440, 1400, 0, -150, 0, {0x10, 0x10}, 0x794f, 0, 240,   16,  1, 999, 0, 0, 0},
    {3, 0, 0, 1600, 2990, 0, -150, 0, {0x10, 0x10}, 0x794f, 0, 240,   16,  1, 999, 0, 0, 0},
    {3, 4, 0,  440, 1400, 0, -150, 0, {0x10, 0x10}, 0x794f, 0, 130,    8,  1, 999, 0, 0, 0},
    {3, 4, 0, 1600, 2990, 0, -150, 0, {0x10, 0x10}, 0x794f, 0, 130,    8,  1, 999, 0, 0, 0},
    {3, 4, 0,  440, 1400, 0, -150, 0, {0x10, 0x10}, 0x794f, 0, 240,   16,  1, 999, 0, 0, 0},
    {3, 4, 0, 1600, 2990, 0, -150, 0, {0x10, 0x10}, 0x794f, 0, 240,   16,  1, 999, 0, 0, 0},
    /* Masakari River (and purified; the room runs along z): the cliff right of the waterfall ended in a straight cut
       (z 1339, its foot slanted off).  The two columns of tiles before the slant (45 units each), front wall, ledge
       and upper wall, stood again after them */
    {10, 1, 1, 130, 195, 0, 1204, 1294, {0x10, 0x10}, 0, 0, 0, 90, 1, 999, 0, 0, 0},
    {10, 1, 1, 130, 195, 0, 1204, 1294, {0x10, 0x10}, 0, 0, 0, 180, 1, 999, 0, 0, 0},
    {10, 1, 1, 130, 195, 0, 1204, 1294, {0x10, 0x10}, 0, 0, 0, 270, 1, 999, 0, 0, 0},
    {10, 1, 1, 130, 195, 0, 1204, 1294, {0x10, 0x10}, 0, 0, 0, 360, 100, 999, 0, 0, 0},
    {10, 1, 1, 130, 195, 0, 1204, 1294, {0x10, 0x10}, 0, 0, 0, 450, 100, 999, 0, 0, 0},
    {10, 1, 1, 130, 195, 0, 1204, 1294, {0x10, 0x10}, 0, 0, 0, 540, 200, 999, 0, 0, 0},
    {10, 1, 1, 130, 195, 0, 1204, 1294, {0x10, 0x10}, 0, 0, 0, 630, 200, 999, 0, 0, 0},
    {10, 1, 1, 130, 195, 0, 1204, 1294, {0x10, 0x10}, 0, 0, 0, 720, 200, 999, 0, 0, 0},
    {10, 5, 1, 130, 195, 0, 1204, 1294, {0x10, 0x10}, 0, 0, 0, 90, 1, 999, 0, 0, 0},
    {10, 5, 1, 130, 195, 0, 1204, 1294, {0x10, 0x10}, 0, 0, 0, 180, 1, 999, 0, 0, 0},
    {10, 5, 1, 130, 195, 0, 1204, 1294, {0x10, 0x10}, 0, 0, 0, 270, 1, 999, 0, 0, 0},
    {10, 5, 1, 130, 195, 0, 1204, 1294, {0x10, 0x10}, 0, 0, 0, 360, 100, 999, 0, 0, 0},
    {10, 5, 1, 130, 195, 0, 1204, 1294, {0x10, 0x10}, 0, 0, 0, 450, 100, 999, 0, 0, 0},
    {10, 5, 1, 130, 195, 0, 1204, 1294, {0x10, 0x10}, 0, 0, 0, 540, 200, 999, 0, 0, 0},
    {10, 5, 1, 130, 195, 0, 1204, 1294, {0x10, 0x10}, 0, 0, 0, 630, 200, 999, 0, 0, 0},
    {10, 5, 1, 130, 195, 0, 1204, 1294, {0x10, 0x10}, 0, 0, 0, 720, 200, 999, 0, 0, 0},
    /* Stormy Mountain 2 (and purified): between the far walls (page 0x12) a slot of sky as high as the frame, left of the
       last two cliffs: the wall left of it (z 288; z 210) twice more, on under the row of tiles that crosses the slot
       (z 342; z 258) */
    {3, 1, 0, 4655, 4775, 0, 285, 290, {0x12, 0x12}, 0x7889, 78, 0, 54, 1, 999, 0, 0, 0},
    {3, 1, 0, 4655, 4775, 0, 285, 290, {0x12, 0x12}, 0x7889, 193, 0, 54, 1, 999, 0, 0, 0},
    {3, 5, 0, 4655, 4775, 0, 285, 290, {0x12, 0x12}, 0x7889, 78, 0, 54, 1, 999, 0, 0, 0},
    {3, 5, 0, 4655, 4775, 0, 285, 290, {0x12, 0x12}, 0x7889, 193, 0, 54, 1, 999, 0, 0, 0},
    {3, 1, 0, 5205, 5330, 0, 205, 215, {0x12, 0x12}, 0x78c9, 100, 0, 48, 1, 999, 0, 0, 0},
    {3, 1, 0, 5205, 5330, 0, 205, 215, {0x12, 0x12}, 0x78c9, 215, 0, 48, 1, 999, 0, 0, 0},
    {3, 5, 0, 5205, 5330, 0, 205, 215, {0x12, 0x12}, 0x78c9, 100, 0, 48, 1, 999, 0, 0, 0},
    {3, 5, 0, 5205, 5330, 0, 205, 215, {0x12, 0x12}, 0x78c9, 215, 0, 48, 1, 999, 0, 0, 0},
    /* ... and the front of the cliff between them (page 0x10) ends in steps, x 4763..4984: stood under itself like the
       slope of the first Stormy Mountain (not its right rim, x 4960 on: that would come out past the outline) */
    {3, 1, 0, 4700, 4910, 0, -150, 0, {0x10, 0x10}, 0x794f, 0, 130, 8, 1, 999, 0, 0, 0},
    {3, 1, 0, 4700, 4910, 0, -150, 0, {0x10, 0x10}, 0x794f, 0, 240, 16, 1, 999, 0, 0, 0},
    {3, 1, 0, 4860, 4960, 0, -150, 0, {0x10, 0x10}, 0x794f, 0, 130, 8, 1, 999, 0, 0, 0},
    {3, 1, 0, 4860, 4960, 0, -150, 0, {0x10, 0x10}, 0x794f, 0, 240, 16, 1, 999, 0, 0, 0},
    {3, 1, 0, 4860, 4960, 0, -150, 0, {0x10, 0x10}, 0x794f, 0, 360, 24, 1, 999, 0, 0, 0},
    {3, 1, 0, 4860, 4960, 0, -150, 0, {0x10, 0x10}, 0x794f, 0, 480, 32, 1, 999, 0, 0, 0},
    {3, 5, 0, 4700, 4910, 0, -150, 0, {0x10, 0x10}, 0x794f, 0, 130, 8, 1, 999, 0, 0, 0},
    {3, 5, 0, 4700, 4910, 0, -150, 0, {0x10, 0x10}, 0x794f, 0, 240, 16, 1, 999, 0, 0, 0},
    {3, 5, 0, 4860, 4960, 0, -150, 0, {0x10, 0x10}, 0x794f, 0, 130, 8, 1, 999, 0, 0, 0},
    {3, 5, 0, 4860, 4960, 0, -150, 0, {0x10, 0x10}, 0x794f, 0, 240, 16, 1, 999, 0, 0, 0},
    {3, 5, 0, 4860, 4960, 0, -150, 0, {0x10, 0x10}, 0x794f, 0, 360, 24, 1, 999, 0, 0, 0},
    {3, 5, 0, 4860, 4960, 0, -150, 0, {0x10, 0x10}, 0x794f, 0, 480, 32, 1, 999, 0, 0, 0},
    /* Masakari Jungle (and purified): the room starts at x -165 while its far trees (z 310) start at x -552, hanging over
       the sky: the ground (its height at x -165 and x 320 is the same), the undergrowth and the far trunks of the first
       485 units once more before it */
    {10, 0, 0, -170, 322, 99, -230, 380, {0x0f, 0x0f}, 0x7993, -485, 0, 0, 1, 999, 0, 0, 0},
    {10, 0, 0, -170, 322, 99, -230, 380, {0x0f, 0x0f}, 0x7a93, -485, 0, 0, 1, 999, 0, 0, 0},
    {10, 0, 0, -170, 322, 99, -230, 380, {0x12, 0x12}, 0x784f, -485, 0, 0, 1, 999, 0, 0, 0},
    {10, 0, 0, -170, 322, 99, -230, 380, {0x12, 0x12}, 0x788f, -485, 0, 0, 1, 999, 0, 0, 0},
    {10, 0, 0, -170, 322, 99, -230, 380, {0x12, 0x12}, 0x78cf, -485, 0, 0, 1, 999, 0, 0, 0},
    {10, 0, 0, -170, 322, 99, -230, 380, {0x12, 0x12}, 0x790f, -485, 0, 0, 1, 999, 0, 0, 0},
    {10, 0, 0, -170, 322, 99, -230, 380, {0x12, 0x12}, 0x7a8f, -485, 0, 0, 1, 999, 0, 0, 0},
    {10, 0, 0, -170, 322, 99, -230, 380, {0x12, 0x12}, 0x7b0f, -485, 0, 0, 1, 999, 0, 0, 0},
    {10, 0, 0, -170, 322, 99, -230, 380, {0x12, 0x12}, 0x7b4f, -485, 0, 0, 1, 999, 0, 0, 0},
    {10, 0, 0, -170, 322, 99, -230, 380, {0x12, 0x12}, 0x7b8f, -485, 0, 0, 1, 999, 0, 0, 0},
    {10, 0, 0, -170, 322, 99, -230, 380, {0x12, 0x12}, 0x7bcf, -485, 0, 0, 1, 999, 0, 0, 0},
    {10, 0, 0, -170, 322, 99, -230, 380, {0x12, 0x12}, 0x7c0f, -485, 0, 0, 1, 999, 0, 0, 0},
    {10, 4, 0, -170, 322, 99, -230, 380, {0x0f, 0x0f}, 0x7993, -485, 0, 0, 1, 999, 0, 0, 0},
    {10, 4, 0, -170, 322, 99, -230, 380, {0x0f, 0x0f}, 0x7a93, -485, 0, 0, 1, 999, 0, 0, 0},
    {10, 4, 0, -170, 322, 99, -230, 380, {0x12, 0x12}, 0x784f, -485, 0, 0, 1, 999, 0, 0, 0},
    {10, 4, 0, -170, 322, 99, -230, 380, {0x12, 0x12}, 0x788f, -485, 0, 0, 1, 999, 0, 0, 0},
    {10, 4, 0, -170, 322, 99, -230, 380, {0x12, 0x12}, 0x78cf, -485, 0, 0, 1, 999, 0, 0, 0},
    {10, 4, 0, -170, 322, 99, -230, 380, {0x12, 0x12}, 0x790f, -485, 0, 0, 1, 999, 0, 0, 0},
    {10, 4, 0, -170, 322, 99, -230, 380, {0x12, 0x12}, 0x7a8f, -485, 0, 0, 1, 999, 0, 0, 0},
    {10, 4, 0, -170, 322, 99, -230, 380, {0x12, 0x12}, 0x7b0f, -485, 0, 0, 1, 999, 0, 0, 0},
    {10, 4, 0, -170, 322, 99, -230, 380, {0x12, 0x12}, 0x7b4f, -485, 0, 0, 1, 999, 0, 0, 0},
    {10, 4, 0, -170, 322, 99, -230, 380, {0x12, 0x12}, 0x7b8f, -485, 0, 0, 1, 999, 0, 0, 0},
    {10, 4, 0, -170, 322, 99, -230, 380, {0x12, 0x12}, 0x7bcf, -485, 0, 0, 1, 999, 0, 0, 0},
    {10, 4, 0, -170, 322, 99, -230, 380, {0x12, 0x12}, 0x7c0f, -485, 0, 0, 1, 999, 0, 0, 0},
    /* Wobbly Wharf (and purified): at the far end the camera looks along the row of blossom cards before the last cliff
       (z 1990) and the GTE drops those nearer than x 3199, so the blossom ended in a straight cut: its last card shown
       (x 3071..3184) once more after it, turned to face the camera */
    {1, 2, 0, 3070, 3186, 0, 1980, 2001, {0x0f, 0x0f}, 0x7ccf, 3184, 0, 2096, 1, 999, 0, -256, 0},
    {1, 2, 0, 3070, 3186, 0, 1980, 2001, {0x0e, 0x0e}, 0x798b, 3184, 0, 2096, 1, 999, 0, -256, 0},
};
static int cur_area, cur_section, cur_props_only, cur_line;
typedef struct { u8 *blk; int size, nq; } Block;

/* the ground carried on rises and falls gently like the rest of the room instead of running flat: a height offset
   (negative = up) of the distance d an extruded vertex lies past the edge vertex it comes from.  A vertex shared by
   two edges gets the same offset from both, so neighbouring strips still meet; d = 0 starts flat (no crease at the
   edge). */
static float hump(float d, float period)                            /* 0 at d = 0, 1 at period / 2, smooth */
{
    float t = d / period;
    t -= (int)t;
    t = t < 0.5f ? 2 * t : 2 - 2 * t;
    return t * t * (3 - 2 * t);
}
/* Height of the waves added at a distance d past the room's edge. */
static float wave(float d, float z)
{
    if (d <= 0 || cur_props_only || cur_line) return 0;               /* (a wall of strata runs level) */
    float zz = z < 0 ? 0 : z > 500 ? 2.0f : z / 250.0f;
    float k = (0.85f + 0.15f * hump(z, 360.0f)) * (1.0f + zz);       /* far hills higher */
    return -(14.0f * hump(d, 300.0f) + 5.0f * hump(d, 170.0f)) * k;
}
static int wave_ex(const void *cs, int nc, int z);
/* one vertex of an extruded quad: the edge vertex e moved to x (end space) with texel u, raised by wave() for its
   distance past the edge's x (ex) */
static void put_v(u8 *d, int s, float x, const Vx *e, float u, float ex)
{
    Vx v = *e;
    {
        float w = wave(ex - x, v.z);
        v.y = (s16)(v.y + (int)(w < 0 ? w - 0.5f : w + 0.5f));
    }
    int xi = (int)(x < 0 ? x - 0.5f : x + 0.5f), ui = (int)(u + 0.5f);
    v.x = (s16)(s * xi);
    v.u = (u8)(ui < 0 ? 0 : ui > 255 ? 255 : ui);
    memcpy(d, &v, 8);
}

typedef struct { int poly, e, x0, x1, z0, z1, ground; } Cand;
#define MAXC 600

/* the end line at depth z: the x of the ground edge there (0 if none) */
static int wave_ex(const void *v, int nc, int z)
{
    const Cand *cs = v;
    int best = 1 << 30, ex = 0;
    for (int i = 0; i < nc; i++) {
        if (cs[i].ground != 1) continue;
        int d = z < cs[i].z0 ? cs[i].z0 - z : z > cs[i].z1 ? z - cs[i].z1 : 0;
        if (d < best) {
            best = d;
            ex = cs[i].x0;
        }
    }
    return ex;
}
/* the end sector of one end (s 1: left, -1: right), carried on reach units past the end, into out */
static void build(const u8 *tbl, int s, Block *out, int reach)
{
    Cand *cs = malloc(sizeof(Cand) * MAXC);
    int nc = 0;
    TR *ft = malloc(sizeof(TR) * MAXT), *gt = malloc(sizeof(TR) * MAXT);
    int nt3[2] = {0, 0}, nprop = 0;
    Poly *ps = malloc(sizeof(Poly) * MAXP);
    FQ *fq = malloc(sizeof(FQ) * MAXQ);
    GQ *gq = malloc(sizeof(GQ) * MAXQ);
    int nf = 0, ng = 0, np, nedge = 0;
    static struct { Vx a, b; } done[400];
    int ndone = 0;
    out->nq = 0;
    out->size = 0;
    if (!ps || !fq || !gq || !cs || !ft || !gt || (np = parse(tbl, ps, s)) <= 0) goto end;
    int end_x = 32767;
    for (int i = 0; i < np; i++)
        if (ps[i].x0 < end_x) end_x = ps[i].x0;
    /* 1. the candidate edges: free, facing outwards, of a surface that goes on */
    for (int i = 0; i < np; i++) {
        const Poly *p = &ps[i];
        if (p->x0 > end_x + REACH) continue;
        const u8 *ring = p->nv == 4 ? RING4 : RING3;
        const Vx *r0 = &p->v[ring[0]], *r1 = &p->v[ring[1]], *r2 = &p->v[ring[2]];
        long long ax = r1->x - r0->x, ay = r1->y - r0->y, az = r1->z - r0->z,
                  bx = r2->x - r0->x, by = r2->y - r0->y, bz = r2->z - r0->z;
        long long nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx;
        if (nx < 0) nx = -nx;
        if (ny < 0) ny = -ny;
        if (nz < 0) nz = -nz;
        if (nx > ny && nx > nz) continue;                              /* faces sideways */
        int ground = 4.0 * (double)ny * (double)ny >= (double)nx * nx + (double)ny * ny + (double)nz * nz;
        int checked = 0, ok = 0;
        for (int e = 0; e < p->nv; e++) {
            const Vx *a = &p->v[ring[e]], *b = &p->v[ring[(e + 1) % p->nv]];
            int dy = b->y - a->y, dz = b->z - a->z, dx = b->x - a->x;
            long long l2 = (long long)dy * dy + (long long)dz * dz;
            if (!l2 || 4 * l2 < (long long)dx * dx) continue;          /* runs along X: nothing to extrude */
            int out_facing = 1;                                        /* the rest of the polygon lies inwards of it */
            for (int k = 0; k < p->nv && out_facing; k++) {
                const Vx *c = &p->v[k];
                if (c == a || c == b) continue;
                double t = ((double)(c->y - a->y) * dy + (double)(c->z - a->z) * dz) / (double)l2;
                if (t < 0) t = 0;
                if (t > 1) t = 1;
                if (c->x <= a->x + t * dx + 0.5) out_facing = 0;
            }
            if (!out_facing) continue;
            int ex0 = a->x < b->x ? a->x : b->x, ey0 = a->y < b->y ? a->y : b->y, ey1 = a->y > b->y ? a->y : b->y;
            int ez0 = a->z < b->z ? a->z : b->z, ez1 = a->z > b->z ? a->z : b->z, blocked = 0;
            /* something further out at this depth and height */
            for (int k = 0; k < np && !blocked; k++) {
                const Poly *q = &ps[k];
                if (q == p || q->x0 >= ex0 - 1 || q->y1 < ey0 - 4 || q->y0 > ey1 + 4) continue;
                if (ez0 == ez1)
                    blocked = q->z0 == q->z1 ? (q->z0 >= ez0 - 1 && q->z0 <= ez0 + 1) : (q->z0 <= ez0 && q->z1 >= ez0);
                else
                    blocked = q->z0 == q->z1 ? (q->z0 > ez0 && q->z0 < ez1)
                                             : ((q->z0 > ez0 ? q->z0 : ez0) < (q->z1 < ez1 ? q->z1 : ez1));
            }
            if (blocked) continue;
            if (!checked) {
                checked = 1;
                ok = tex_reused(ps, np, p) || (ground && chain(ps, np, p) >= 3);
            }
            if (!ok) break;
            if (cur_line && (a->x != cur_line || b->x != cur_line)) continue;
            if (nc < MAXC) {
                Cand *c = &cs[nc++];
                c->poly = i;
                c->e = e;
                c->x0 = ex0;
                c->x1 = a->x > b->x ? a->x : b->x;
                c->z0 = ez0;
                c->z1 = ez1;
                c->ground = ground && ez1 > ez0;
            }
        }
    }
    if (cur_props_only) nc = 0;
    /* 2. where the room ends at each depth: the outermost ground edges (a ledge inside the room has the end's own
          ground further out at its depth).  Cards and risers count only at or past that line: a tree that stands
          inside the 4:3 picture keeps its outline. */
    for (int i = 0; i < nc; i++) {
        if (!cs[i].ground) continue;
        for (int k = 0; k < nc; k++)
            if (k != i && cs[k].ground && cs[k].x0 < cs[i].x0 - 8
                && (cs[k].z0 > cs[i].z0 ? cs[k].z0 : cs[i].z0) < (cs[k].z1 < cs[i].z1 ? cs[k].z1 : cs[i].z1)) {
                cs[i].ground = -1;
                break;
            }
    }
    for (int i = 0; i < nc; i++) {
        Cand *c = &cs[i];
        if (c->ground == 1) continue;
        if (c->ground == -1) {
            c->poly = -1;
            continue;
        }
        int lim = -32768, best = 1 << 30, near = -32768;
        for (int k = 0; k < nc; k++) {
            if (cs[k].ground != 1) continue;
            if (cs[k].z0 - 64 <= c->z1 && cs[k].z1 + 64 >= c->z0) {
                if (cs[k].x1 > lim) lim = cs[k].x1;
            }
            int d = c->z0 > cs[k].z1 ? c->z0 - cs[k].z1 : cs[k].z0 > c->z1 ? cs[k].z0 - c->z1 : 0;
            if (d < best) {
                best = d;
                near = cs[k].x1;
            }
        }
        if (lim == -32768) lim = near;
        if (lim == -32768 || c->x0 > lim + 16) c->poly = -1;
    }
    /* 3. each edge carried on */
    for (int ci = 0; ci < nc; ci++) {
        if (cs[ci].poly < 0) continue;
        const Poly *p = &ps[cs[ci].poly];
        const u8 *ring = p->nv == 4 ? RING4 : RING3;
        int ground = cs[ci].ground;
        {
            int e = cs[ci].e;
            const Vx *a = &p->v[ring[e]], *b = &p->v[ring[(e + 1) % p->nv]];
            int dup = 0;
            for (int k = 0; k < ndone && !dup; k++)
                dup = (same_pos(&done[k].a, a) && same_pos(&done[k].b, b))
                      || (same_pos(&done[k].a, b) && same_pos(&done[k].b, a));
            if (dup) continue;
            if (ndone < 400) {
                done[ndone].a = *a;
                done[ndone].b = *b;
                ndone++;
            }
            /* texel density along X (texels per unit, signed) from the edge's neighbours in the ring */
            const Vx *na = &p->v[ring[(e + p->nv - 1) % p->nv]], *nb = &p->v[ring[(e + 2) % p->nv]];
            float rho = 0;
            int nr = 0;
            if (na->x - a->x >= 1) {
                rho += (float)(na->u - a->u) / (na->x - a->x);
                nr++;
            }
            if (nb->x - b->x >= 1) {
                rho += (float)(nb->u - b->u) / (nb->x - b->x);
                nr++;
            }
            if (nr) rho /= nr;
            int t0, t1;
            tile(ps, np, p, &t0, &t1);
            float abs_rho = rho < 0 ? -rho : rho;
            /* no usable tile: the edge's texel column */
            if (abs_rho < 0.01f || (t1 - t0) < 4 || (t1 - t0) / abs_rho < 8) rho = abs_rho = 0;
            float xa = a->x, xb = b->x, ua = a->u, ub = b->u, xend = (xa < xb ? xa : xb) - reach;
            int ia = ring[e], ib = ring[(e + 1) % p->nv];
            u32 ca = p->col[p->gour ? ia : 0] & 0xFFFFFF, cb = p->col[p->gour ? ib : 0] & 0xFFFFFF;
            nedge++;
            if (port_verbose > 1)
                port_printf("[port] ws edge: %s cmd %02x tp %04x cl %04x a (%d,%d,%d u%d v%d) b (%d,%d,%d u%d v%d) "
                            "poly x %d..%d u %d..%d v %d..%d tile %d..%d rho %.3f ground %d\n", s > 0 ? "L" : "R",
                            p->cmd, p->tpage, p->clut, a->x, a->y, a->z, a->u, a->v, b->x, b->y, b->z, b->u, b->v,
                            p->x0, p->x1, p->u0, p->u1, p->v0, p->v1, t0, t1, rho, ground);
            /* pieces of at most PIECE units, each ending where the tile wraps */
            for (int guard = 0; guard < 64; guard++) {
                float xl = xa < xb ? xa : xb, next_x = xl - PIECE, wrap = -1e9f;
                if (xl <= xend + 0.5f) break;
                if (rho != 0) {
                    float wa = rho > 0 ? xa - (ua - t0) / rho : xa - (t1 - ua) / -rho;
                    float wb = rho > 0 ? xb - (ub - t0) / rho : xb - (t1 - ub) / -rho;
                    wrap = wa < wb ? wa : wb;
                    if (wrap > xl - 0.5f) {                     /* at the tile's end already */
                        ua = ub = rho > 0 ? t1 : t0;
                        continue;
                    }
                    if (wrap > next_x) next_x = wrap;
                }
                if (next_x < xend) next_x = xend;
                float ua2 = ua - rho * (xa - next_x), ub2 = ub - rho * (xb - next_x);
                if (ua2 < t0) ua2 = t0;
                if (ua2 > t1) ua2 = t1;
                if (ub2 < t0) ub2 = t0;
                if (ub2 > t1) ub2 = t1;
                if (rho == 0) {
                    ua2 = ua;
                    ub2 = ub;
                }
                if (nf + ng >= MAXQ) goto pack;
                /* the quad on the other side of the edge, same facing: ring (b, a, a', b') = strip order b, a, b',
                   a' */
                u8 *d = p->gour ? gq[ng].g : fq[nf].flat, *vp;
                u32 w0 = cb | ((u32)(p->cmd | 8) << 24);
                memcpy(d, &p->clut, 2);
                memcpy(d + 2, &p->tpage, 2);
                memcpy(d + 4, &w0, 4);
                vp = d + 8;
                if (p->gour) {
                    memcpy(d + 8, &ca, 4);
                    memcpy(d + 12, &cb, 4);
                    memcpy(d + 16, &ca, 4);
                    vp = d + 20;
                    ng++;
                } else nf++;
                put_v(vp, s, xb, b, ub, b->x);
                put_v(vp + 8, s, xa, a, ua, a->x);
                put_v(vp + 16, s, next_x, b, ub2, b->x);
                put_v(vp + 24, s, next_x, a, ua2, a->x);
                xa = xb = next_x;
                ua = ua2;
                ub = ub2;
                if (rho != 0 && next_x <= wrap + 0.01f) ua = ub = rho > 0 ? t1 : t0;
            }
        }
    }
pack:
    /* the PROPS of this room and end, copied */
    for (unsigned pi = 0; pi < sizeof PROPS / sizeof PROPS[0]; pi++) {
        if (PROPS[pi].area != cur_area || PROPS[pi].section != cur_section || PROPS[pi].end != (s < 0)) continue;
        if (port_ws_cull < PROPS[pi].pad0 || port_ws_cull > PROPS[pi].pad1) continue;
        for (int i = 0; i < np; i++) {
            const Poly *p = &ps[i];
            int rx0 = s > 0 ? p->x0 : -p->x1, rx1 = s > 0 ? p->x1 : -p->x0;
            if (p->tpage != PROPS[pi].tp[0] && p->tpage != PROPS[pi].tp[1]) continue;
            if (PROPS[pi].clut && p->clut != PROPS[pi].clut) continue;
            if (rx0 < PROPS[pi].x0 || rx1 > PROPS[pi].x1 || p->y0 > PROPS[pi].y1 || p->z0 < PROPS[pi].z0
                || p->z1 > PROPS[pi].z1) continue;
            u8 *d;
            if (p->nv == 4) {
                if (nf + ng >= MAXQ) break;
                d = p->gour ? gq[ng++].g : fq[nf++].flat;
            }
            else {
                if (nt3[0] + nt3[1] >= MAXT) break;
                d = p->gour ? gt[nt3[1]++].t : ft[nt3[0]++].t;
            }
            /* a turned copy faces the other way: swap the vertex pairs so that it is not culled (the command byte
               stays with the first colour word) */
            static const u8 fwd[4] = {0, 1, 2, 3}, rev4[4] = {1, 0, 3, 2}, rev3[4] = {1, 0, 2, 3};
            const u8 *ord = !PROPS[pi].tz ? fwd : p->nv == 4 ? rev4 : rev3;
            memcpy(d, &p->clut, 2);
            memcpy(d + 2, &p->tpage, 2);
            memcpy(d + 4, &p->col[ord[0]], 3);
            memcpy(d + 7, (const u8 *)&p->col[0] + 3, 1);
            d += 8;
            if (p->gour)
                for (int j = 1; j < p->nv; j++) {
                    memcpy(d, &p->col[ord[j]], 4);
                    d += 4;
                }
            for (int j = 0; j < p->nv; j++) {
                Vx v = p->v[ord[j]];
                float px = PROPS[pi].tz ? PROPS[pi].dx : PROPS[pi].dx + (PROPS[pi].x0 + PROPS[pi].x1) / 2;
                int pz = PROPS[pi].dz + (PROPS[pi].z0 + PROPS[pi].z1) / 2;
                float lift = wave(wave_ex(cs, nc, pz) - px, pz);
                if (PROPS[pi].tz) {
                    int along = s * v.x - PROPS[pi].x0;
                    v.x = (s16)(PROPS[pi].dx + along * PROPS[pi].tx / 256);
                    v.z = (s16)(PROPS[pi].dz + along * PROPS[pi].tz / 256);
                    v.y = (s16)(v.y + (int)lift + PROPS[pi].dy + along * PROPS[pi].slope / 256);
                } else {
                    v.x = (s16)(s * v.x + PROPS[pi].dx);
                    v.y = (s16)(v.y + (int)lift + PROPS[pi].dy);
                    v.z = (s16)(v.z + PROPS[pi].dz);
                }
                memcpy(d, &v, 8);
                d += 8;
            }
            nprop++;
        }
    }
    /* the block: flat triangles, flat quads, gouraud triangles, gouraud quads (each a count and its packets), then
       16 zero bytes */
    if (nf + ng + nt3[0] + nt3[1]) {
        int size = 4 + nt3[0] * 32 + 4 + nf * 40 + 4 + nt3[1] * 40 + 4 + ng * 52 + 16;
        u8 *b = out->blk = realloc(out->blk, size), *d = b;
        if (b) {
            u32 c;
            c = nt3[0];
            memcpy(d, &c, 4);
            d += 4;
            for (int i = 0; i < nt3[0]; i++) {
                memcpy(d, ft[i].t, 32);
                d += 32;
            }
            c = nf;
            memcpy(d, &c, 4);
            d += 4;
            memcpy(d, fq, nf * 40);
            d += nf * 40;
            c = nt3[1];
            memcpy(d, &c, 4);
            d += 4;
            memcpy(d, gt, nt3[1] * 40);
            d += nt3[1] * 40;
            c = ng;
            memcpy(d, &c, 4);
            d += 4;
            memcpy(d, gq, ng * 52);
            d += ng * 52;
            memset(d, 0, 16);
            out->size = size;
            out->nq = nf + ng + nt3[0] + nt3[1];
        }
    }
    if (port_verbose)
        port_printf("[port] ws edge: %s end, %d polygons read, %d edges carried on, %d polygons of a prop copied: "
                    "%d quads, %d triangles\n",
                    s > 0 ? "left" : "right", np, nedge, nprop, nf + ng, nt3[0] + nt3[1]);
end:
    free(ps);
    free(fq);
    free(gq);
    free(cs);
    free(ft);
    free(gt);
}

/* the rooms looked at (area, section, ends: 1 = left, 2 = right) */
static const struct { u8 area, section, ends, props_only, whole; s16 line, from; } ROOMS[] = {
    {0, 0, 1, 0, 0, 0},       /* Village of All Beginnings, the first room: its left end (the right end is the way on) */
    {1, 0, 1, 1, 1, 0, 1250},  /* Forest of 100 Flowers, main room: the far forest's left end (from: only once the camera
                                  is so far in that the first trees hide where the copy itself ends) */
    {1, 1, 2, 1, 0, 0},     /* Forest of 100 Flowers, right entrance: its right end, the rock with the cave door on its
                           platform (props_only: nothing is extruded, the PROPS entries are stood level; the generic
                           rule would carry on the top of the wall behind the rock and miss the planks) */
    {3, 0, 1, 1, 1, 0},    /* Stormy Mountain and the purified one: the rock under the slope (whole: PROPS along the whole */
    {3, 4, 1, 1, 1, 0},    /* room, listed wherever the camera is) */
    {3, 1, 1, 1, 1, 0, 0},  /* Stormy Mountain 2 and the purified one: the far wall and the last cliff */
    {3, 5, 1, 1, 1, 0, 0},
    {1, 2, 1, 1, 1, 0},    /* Wobbly Wharf: the blossom at its far end */
    {3, 3, 1, 0, 0, -60},  /* the Phoenix's tower: the wall at its left end (line: only edges at this x are carried on;
                              the generic rule took a ledge and the far pillars too) */
    {10, 0, 1, 1, 0, 0},   /* Masakari Jungle and the purified one: the ground before the start */
    {10, 4, 1, 1, 0, 0},
    {10, 1, 2, 1, 0, 0},   /* Masakari River and the purified one: the cliff right of the waterfall */
    {10, 5, 2, 1, 0, 0},
};
/* Which ends of the room are continued (bit 0 = left, bit 1 = right). */
static int room_ends(int area, int section)
{
    if (port_ws_edge >= 2) return 3;
    for (unsigned i = 0; i < sizeof ROOMS / sizeof ROOMS[0]; i++)
        if (ROOMS[i].area == area && ROOMS[i].section == section) return ROOMS[i].ends;
    return 0;
}
/* Tells whether only the room's objects are repeated, not its ground. */
static int room_props_only(int area, int section)
{
    for (unsigned i = 0; i < sizeof ROOMS / sizeof ROOMS[0]; i++)
        if (ROOMS[i].area == area && ROOMS[i].section == section) return ROOMS[i].props_only;
    return 0;
}

/* Tells whether the room's edge is continued in a straight line. */
static int room_line(int area, int section)
{
    for (unsigned i = 0; i < sizeof ROOMS / sizeof ROOMS[0]; i++)
        if (ROOMS[i].area == area && ROOMS[i].section == section) return ROOMS[i].line;
    return 0;
}
/* Position from which the room's edge is continued. */
static int room_from(int area, int section)
{
    for (unsigned i = 0; i < sizeof ROOMS / sizeof ROOMS[0]; i++)
        if (ROOMS[i].area == area && ROOMS[i].section == section) return ROOMS[i].from;
    return 0;
}
/* Tells whether the room is repeated whole. */
static int room_whole(int area, int section)
{
    for (unsigned i = 0; i < sizeof ROOMS / sizeof ROOMS[0]; i++)
        if (ROOMS[i].area == area && ROOMS[i].section == section) return ROOMS[i].whole;
    return 0;
}

static Block blocks[2];
/* what blocks[] were built for */
static u32 cur_key;
static const u8 *cur_tbl;
static int cur_reach;

/* called from port_ws_area_model_link with the game's (merged) block list of this frame: adds the end sectors while
   the first / last sector of the model is listed.  list: [3] = count, u32 pointers from +4, room for 88. */
void port_ws_edge_blocks(char *list, const u8 *tbl, int area, int section)
{
    if (!port_ws_cull || !port_ws_edge || !tbl) return;
    int ends = room_ends(area, section), n = tbl[0], whole = room_whole(area, section);
    int from = room_from(area, section);
    if (!ends || n < 2) return;
    if (from && *(volatile s16 *)PORT_SPAD(0x176) < from) return;
    const s32 *off = (const s32 *)(tbl + 4);
    u32 key = (u32)n * 2654435761u;
    int reach = 3 * port_ws_cull + 96;
    for (int i = 0; i < n; i++) key = (key ^ (u32)off[i]) * 16777619u;
    for (int i = 0; i < 64; i++) key = (key ^ tbl[off[0] + i]) * 16777619u;
    if (key != cur_key || tbl != cur_tbl || reach != cur_reach || area != cur_area || section != cur_section) {
        cur_key = key;
        cur_tbl = tbl;
        cur_reach = reach;
        cur_area = area;
        cur_section = section;
        cur_props_only = room_props_only(area, section);
        cur_line = room_line(area, section);
        build(tbl, 1, &blocks[0], reach);
        build(tbl, -1, &blocks[1], reach);
    }
    /* near an end (one of its four outermost sectors listed): those four all drawn (the game's own selection leaves
       the outermost out: the 4:3 camera never showed it), then the end's block */
    int cnt = (u8)list[3], near[2] = {0, 0};
    for (int k = 0; k < cnt; k++) {
        u32 e = ((u32 *)list)[1 + k];
        for (int j = 0; j < 4 && j < n; j++) {
            near[0] |= e == (u32)(unsigned long)tbl + off[j];
            near[1] |= e == (u32)(unsigned long)tbl + off[n - 1 - j];
        }
    }
    for (int e = 0; e < 2; e++) {
        if (!(ends & (1 << e)) || !blocks[e].nq || (!near[e] && !whole)) continue;
        for (int j = whole ? 4 : 0; j <= 4 && j <= n; j++) {
            u32 sector = j == 4 ? (u32)(unsigned long)blocks[e].blk : (u32)(unsigned long)tbl + off[e ? n - 1 - j : j];
            int k;
            if (j == 4 && n < 4) { /* (short models: every sector is an end sector) */ }
            if (j < 4 && j >= n) continue;
            cnt = (u8)list[3];
            for (k = 0; k < cnt; k++)
                if (((u32 *)list)[1 + k] == sector) break;
            if (k < cnt) continue;
            if (cnt >= 88) return;
            ((u32 *)list)[1 + cnt] = sector;
            list[3] = cnt + 1;
        }
    }
}
