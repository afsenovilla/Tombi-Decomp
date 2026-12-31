/* Joins of a room's model that do not close (docs/PORT.md "Joins that do not close").
 *
 * A side-scrolling room is one WMD model cut into 80-unit sectors.  Here and there two polygons that should share an
 * edge have it one to three units apart (the balloon trees of the Forest of 100 Flowers): at the PS1's resolution
 * that is a pixel of sky now and then, at a higher internal resolution a crack along the whole join.  The model closes
 * some of these joins with slivers of its own, but the game culls a quad by its first triangle, and where a sliver's
 * first triangle has no area (its first corner twice) it is never drawn.
 *
 * This makes a sliver
 *   - of each of those quads of the model;
 *   - for every pair of free edges (used by one polygon only) whose ends lie within NEAR units of each other, between
 *     the two, in the first polygon's texels along its edge;
 * laid triangle by triangle and both ways round.  The slivers of a sector are one more block in the model's own format,
 * drawn by the game's drawer while the game draws that sector.  Built once per room.  The original picture (4:3,
 * internal resolution 1) keeps the original's pixels: nothing runs there. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "port_runtime.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef short s16;
typedef uint32_t u32;

extern int port_ws_cull, port_internal_res;

#define NEAR 3
#define SECTORS 88                              /* what the draw list holds */
#define MAXE 48000
#define MAXS 512                                /* slivers per room */

typedef struct { s16 x, y, z; u8 u, v; } Vx;
typedef struct { u16 clut, tpage; Vx v[2]; u32 col[2]; int poly, sector, shared; } Edge;
typedef struct { u16 clut, tpage; Vx a[2], b[2]; u32 col[2]; int sector; } Sliver;    /* between the edges a and b */
typedef struct { u16 clut, tpage; u32 col[4]; Vx v[4]; } Gt4;        /* a gouraud textured quad of the model */

static struct { u32 n[3], quads; Gt4 q[]; } *blk[SECTORS];           /* (the three kinds before it: none) */
static const u8 *cur_tbl;
static u32 cur_key;
static Sliver *sl;
static int sl_n;

/* Checks if two points are the same. */
static int same(const Vx *a, const Vx *b) { return a->x == b->x && a->y == b->y && a->z == b->z; }
/* Checks if two points are almost the same. */
static int close_to(const Vx *a, const Vx *b)
{
    return abs(a->x - b->x) <= NEAR && abs(a->y - b->y) <= NEAR && abs(a->z - b->z) <= NEAR;
}
/* Number for the place of a point, to find it fast. */
static u32 place(const Vx *a) { return (u32)a->x * 73856093u ^ (u32)a->y * 19349663u ^ (u32)a->z * 83492791u; }

/* every edge of the model -> e[], the ones two polygons use marked, and its undrawn slivers -> sl[]; the count of
   edges, -1: not a model this file knows */
static int edges(const u8 *tbl, Edge *e)
{
    static const u8 RING[2][4] = {{0, 1, 2, 0}, {0, 1, 3, 2}};
    int n = tbl[0], ne = 0, np = 0;
    const int32_t *off = (const int32_t *)(tbl + 4);
    int *hash = calloc(65536, sizeof *hash), *next = malloc(MAXE * sizeof *next);
    if (!hash || !next) ne = -1;
    for (int i = 0; i < n && ne >= 0; i++) {
        const u8 *p = tbl + off[i];
        for (int kind = 0; kind < 4 && ne >= 0; kind++) {            /* flat, then gouraud; triangles, then quads */
            u32 count;
            int nv = kind & 1 ? 4 : 3, gour = kind >= 2;
            memcpy(&count, p, 4);
            p += 4;
            if (count > 4000 || ne + (int)count * nv > MAXE) ne = -1;
            for (u32 k = 0; k < count && ne >= 0; k++, np++) {
                Vx v[4];
                u32 col[4];
                u16 clut, tpage;
                memcpy(&clut, p, 2);
                memcpy(&tpage, p + 2, 2);
                for (int j = 0; j < 4; j++) memcpy(&col[j], p + (gour && j < nv ? 4 + 4 * j : 4), 4);
                p += gour ? 4 + 4 * nv : 8;
                memcpy(v, p, 8 * (size_t)nv);
                p += 8 * nv;
                if (nv == 4 && sl_n < MAXS && ((same(&v[0], &v[2]) && close_to(&v[1], &v[3])) ||
                                               (same(&v[0], &v[1]) && close_to(&v[2], &v[3])))) {
                    int x = same(&v[0], &v[2]) ? 1 : 2;              /* the edge 0-x and the one across it */
                    sl[sl_n++] = (Sliver){clut, tpage, {v[0], v[x]}, {v[3 - x], v[3]},
                                          {col[0] & 0xFFFFFF, col[x] & 0xFFFFFF}, i};
                }
                for (int j = 0; j < nv; j++) {
                    int a = RING[nv == 4][j], b = RING[nv == 4][(j + 1) % nv];
                    if (same(&v[a], &v[b])) continue;
                    u32 h = (place(&v[a]) + place(&v[b])) * 2654435761u >> 16;
                    int shared = 0;
                    for (int f = hash[h]; f; f = next[f - 1]) {
                        Edge *o = &e[f - 1];
                        if ((same(&o->v[0], &v[a]) && same(&o->v[1], &v[b]))
                            || (same(&o->v[0], &v[b]) && same(&o->v[1], &v[a])))
                            shared = o->shared = 1;
                    }
                    e[ne] = (Edge){clut, tpage, {v[a], v[b]}, {col[a] & 0xFFFFFF, col[b] & 0xFFFFFF}, np, i, shared};
                    next[ne] = hash[h];
                    hash[h] = ++ne;
                }
            }
        }
    }
    free(hash);
    free(next);
    return ne;
}

/* a sliver as triangles (a quad with its last corner twice), both ways round -> q[], at most 4; how many */
static u32 lay(Gt4 *q, const Sliver *s)
{
    u32 n = 0;
    for (int k = 0; k < 4; k++) {
        /* a0 a1 b0 and a1 b1 b0: corner 0..3 = a0 a1 b0 b1 */
        static const u8 TRI[4][4] = {{0, 1, 2, 2}, {1, 0, 2, 2}, {1, 3, 2, 2}, {3, 1, 2, 2}};
        int shut = k >> 1;                      /* the end where the two edges must not meet */
        if (same(&s->a[shut], &s->b[shut])) continue;
        q[n].clut = s->clut;
        q[n].tpage = s->tpage;
        for (int j = 0; j < 4; j++) {
            int c = TRI[k][j], end = c & 1;
            const Vx *at = c & 2 ? &s->b[end] : &s->a[end];
            q[n].v[j] = (Vx){at->x, at->y, at->z, s->a[end].u, s->a[end].v};
            q[n].col[j] = s->col[end];
        }
        q[n++].col[0] |= 0x3C000000;            /* the packet's code */
    }
    return n;
}

/* Adds a thin triangle that covers a crack. */
static void add(const Edge *a, const Vx *b0, const Vx *b1)
{
    sl[sl_n++] = (Sliver){a->clut, a->tpage, {a->v[0], a->v[1]}, {*b0, *b1}, {a->col[0], a->col[1]}, a->sector};
}

/* Finds the cracks of a model and the triangles that cover them. */
static void build(const u8 *tbl)
{
    Edge *e = malloc(MAXE * sizeof *e);
    int ne = 0, free_n = 0, own;
    sl = malloc(MAXS * sizeof *sl);
    sl_n = 0;
    for (int i = 0; i < SECTORS; i++) {
        free(blk[i]);
        blk[i] = 0;
    }
    if (e && sl) ne = edges(tbl, e);
    if (ne < 0) sl_n = 0;
    own = sl_n;
    for (int i = 0; i < ne; i++)
        if (!e[i].shared) e[free_n++] = e[i];
    for (int i = 0; i < free_n; i++)
        for (int j = i + 1; j < free_n && sl_n < MAXS; j++) {
            const Vx *a = e[i].v, *b = e[j].v;
            if (e[i].poly == e[j].poly) continue;
            if (close_to(&a[0], &b[0]) && close_to(&a[1], &b[1])) add(&e[i], &b[0], &b[1]);
            else if (close_to(&a[0], &b[1]) && close_to(&a[1], &b[0])) add(&e[i], &b[1], &b[0]);
        }
    for (int i = 0; i < sl_n; i++) {
        int s = sl[i].sector, n = 0;
        if (s >= SECTORS || blk[s]) continue;
        for (int k = i; k < sl_n; k++) n += sl[k].sector == s;
        if (!(blk[s] = calloc(1, sizeof *blk[s] + (size_t)n * 4 * sizeof(Gt4) + 64))) break;    /* (+ 64: no others) */
        for (int k = i; k < sl_n; k++)
            if (sl[k].sector == s) blk[s]->quads += lay(&blk[s]->q[blk[s]->quads], &sl[k]);
    }
    if (getenv("PORT_SEAMS_LOG"))
        port_printf("[port] model seams: %d undrawn slivers, %d joins (%d free edges)\n", own, sl_n - own, free_n);
    free(e);
    free(sl);
}

/* the frame's block list (port_ws_area_model_link): [3] = count, u32 pointers from +4, room for 88 */
void port_model_seams(char *list, const u8 *tbl)
{
    /* no block listed: the room may have no model of its own (AREA00 s3, the 100 Year Old Man's Hut), and WMD_DATA then
       still points at the last room's place in RAM, where anything may be by now: tbl must not be read */
    int cnt = (u8)list[3];
    if ((!port_ws_cull && port_internal_res <= 1) || !cnt || !tbl || tbl[0] < 2) return;
    int n = tbl[0];
    const int32_t *off = (const int32_t *)(tbl + 4);
    u32 key = (u32)n * 2654435761u;
    for (int i = 0; i < n; i++) key = (key ^ (u32)off[i]) * 16777619u;
    for (int i = 0; i < 64; i++) key = (key ^ tbl[off[0] + i]) * 16777619u;
    if (key != cur_key || tbl != cur_tbl) {
        cur_key = key;
        cur_tbl = tbl;
        build(tbl);
    }
    for (int k = 0, had = cnt; k < had; k++)
        for (int i = 0; i < n && i < SECTORS; i++)
            if (blk[i] && cnt < SECTORS && ((u32 *)list)[1 + k] == (u32)(uintptr_t)tbl + (u32)off[i]) {
                ((u32 *)list)[1 + cnt++] = (u32)(uintptr_t)blk[i];
                list[3] = (char)cnt;
            }
}
