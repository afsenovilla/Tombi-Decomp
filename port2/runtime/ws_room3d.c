/* --widescreen: the front wall of the 3D side rooms carried on sideways (docs/PORT.md "Widescreen", "3D room walls").
 *
 * The Haunted Mansion's rooms (AREA04 s4 ... s19) are one small WMD model each, drawn by the area list
 * (drawAreaModelList / drawModelUnlit) through a camera that looks straight at them (fixed in s10, s11, s15, s19;
 * scrolling between two limits in the others; now and then it turns a few degrees about Y, seen in s7 and s14): a
 * faceted stone wall facing the viewer with the room let into it.  The wall is as wide as the 4:3 picture needs and
 * no wider: it ends on both sides in a straight vertical line of free polygon edges a few columns past the 4:3 frame
 * (measured: screen x -29 / 359 in s10 and s19, -14 / 361 in s11, -14 / 378 in s15), so a wide frame showed the
 * clear colour beyond it.  Nothing is culled there (the culls are already wide, and a reference with
 * PORT_WSXTRA=300 draws the same primitives): the geometry does not exist.
 *
 * This builds, per frame key (the model's bytes, the strip width and the camera), one extra block in the model's own
 * format and adds it to the game's draw list, so the game's drawer, GTE, culls and ordering table draw it.  Per side:
 *   - the wall's end is the vertical line that carries the most free, front-facing polygon edges (edges used by one
 *     polygon only, both vertices at the same x, the polygon lying inwards of it);
 *   - from every such edge the wall goes on outwards in its own plane (the edge vertices keep their z) as columns of
 *     facets: a grid whose first line is the edge itself (same vertices: no crack), the others 48 units apart with
 *     every vertex moved a little (by a hash of its row height and column), each cell a quad or two triangles;
 *   - the facet next to an edge takes the colour of the polygon it continues (the join is one more facet line of the
 *     wall, not a change of tone); the others take one of the colours of the polygons along that end, so each side
 *     keeps its own light (the model is darker on one side);
 *   - every facet is textured like the model's: its own piece of the wall's stone tile (the UV box the polygons of
 *     that page and palette use), unrotated or turned a quarter, at the model's texel density (9 texels per 16 units;
 *     measured median 0.51-0.57); a facet whose colour comes from a polygon of another page or palette (s13's back
 *     wall) takes that polygon's stone;
 *   - where the end line changes depth (s13, left: the front wall above, the room's back wall 90 units behind it
 *     below) each part goes on at its own depth and takes its colours from its own part only; where the line stops
 *     short of the model's height at a cut corner (a free slanting edge from the line's end to the model's bottom:
 *     a hole in the 4:3 picture too) the line is carried on to that height and the corner is closed with one facet;
 *   - the columns: as many as the frame's edge needs at the wall's depth for the camera of the frame (with a turned
 *     camera, until the outer line projects past the frame's edge).
 * Nothing is mirrored and nothing is drawn that the wall does not consist of already.  Integers only; every random
 * value is a hash of the position, taken in its own statement, so i386 and wasm2c build the same block and a wider
 * strip starts with the columns of a narrower one.
 *
 * Off by default: a room is extended when it is in ROOMS and approved there, or named by --ws-room3d-rooms, or with
 * --ws-room3d on (every room of the table).  Without --widescreen nothing here runs. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "port_runtime.h"
#include "ws_heap.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef short s16;
typedef int s32;

extern int port_ws_cull;
extern int port_zoom_top;                /* --zoom-out: rows over the 4:3 frame */
extern unsigned long port_gte_cfc2(int);

/* 1: the approved rooms (default), 0: off, 3: every room of the table (main.c) */
int port_ws_room3d_on = 1;
const char *port_ws_room3d_rooms;        /* --ws-room3d-rooms A:S,A:S,... (decimal; "all" = every room of the table) */

/* the rooms looked at (the debug select's numbers); approved: on by default once the user has seen the room */
static const struct { u8 area, sec, approved; } ROOMS[] = {
    {4, 10, 1},        /* Haunted Mansion, pink stone room with the pedestal */
    {4, 11, 1},        /* the two rooms with the side doors (one model, one above the other) */
    {4, 15, 1},        /* the fireplace room */
    {4, 19, 1},        /* the teal room (s10's model, tinted) */
    /* the other twelve (2026-11-16; their cameras scroll between two limits): not approved yet */
    {4, 4, 1},         /* Sunny Room (white clear colour: 16 white columns at the right limit) */
    {4, 5, 1},         /* Thief's Room One (s15's model, orange) */
    {4, 6, 1},         /* Swimming Room */
    {4, 7, 1},         /* Keyhole Room (tall) */
    {4, 8, 1},         /* Hiding Room (tall) */
    {4, 9, 1},         /* Room of Tribulation */
    {4, 12, 1},        /* Trap Room */
    /* Trick Room (tall; its left end is the front wall above and the back wall below, with a cut corner) */
    {4, 13, 1},
    {4, 14, 1},        /* Sun Torch Stand */
    {4, 16, 1},        /* Shadow Room (s4's model) */
    {4, 17, 1},        /* Thief's Room Two (s15's model, pink) */
    {4, 18, 1},        /* Thief's Room Three (s15's model, green) */
};
/* Tells whether a 3D room gets the extra top. */
static int room_enabled(int area, int sec)
{
    for (unsigned i = 0; i < sizeof ROOMS / sizeof ROOMS[0]; i++) {
        if (ROOMS[i].area != area || ROOMS[i].sec != sec) continue;
        const char *names = port_ws_room3d_rooms;
        if (names) {
            if (!strcmp(names, "all")) return 1;
            while (*names) {
                int a, s, n = 0;
                if (sscanf(names, "%d:%d%n", &a, &s, &n) == 2 && a == area && s == sec) return 1;
                while (*names && *names != ',') names++;
                if (*names == ',') names++;
            }
            return 0;
        }
        return port_ws_room3d_on == 3 || (port_ws_room3d_on && ROOMS[i].approved);
    }
    return 0;
}

typedef struct { s16 x, y, z; u8 u, v; } Vx;
typedef struct {
    u16 clut, tpage;
    u8 cmd, nv, gour, pad;
    u32 col[4];
    Vx v[4];
} Poly;
typedef struct { s16 y0, z0, y1, z1; int poly; } Seg;        /* a free edge of the wall's end, y0 < y1 */

#define MAXP 1024
#define MAXS 48                           /* edges per side */
#define MAXN 640                          /* packets per kind */
#define COLW 48                           /* column width, units */
#define JX 12                             /* a vertex moves up to +-JX along x, +-JY along y */
#define JY 16
#define MAXCOL 12

/* the tables on the heap (ws_heap.h): polys and blk while the room is shown (the model is read every frame, the game
   draws blk), the packets while the extension is made */
#define BLK (16 + MAXN * (32 + 40 + 40 + 52) + 16)
static Poly (*polys);                     /* the model's polygons (parse) */
static int poly_count;
/* the new flat triangles / quads and gouraud triangles / quads (facet) */
static u8 (*ft3)[32], (*ft4)[40], (*gt3)[40], (*gt4)[52];
static int n3, n4, g3, g4;
static u8 (*blk);                         /* the extra block handed to the game's draw list */
static int blk_polys;
static u32 cur_key;
static int have_key;
static const WsTab ROOM_TABS[] = { WS_T(polys, MAXP), WS_T(blk, BLK) };
static const WsTab GEN_TABS[] = { WS_T(ft3, MAXN), WS_T(ft4, MAXN), WS_T(gt3, MAXN), WS_T(gt4, MAXN) };
static void room3d_reset(void)            /* (the room changed: blk goes, made again on the way back) */
{
    have_key = 0;
    blk_polys = 0;
}

static const u8 RING3[3] = {0, 1, 2}, RING4[4] = {0, 1, 3, 2};

/* a hash of three values (the positions' "random" values) */
static u32 hsh(u32 a, u32 b, u32 c)
{
    u32 h = a * 0x9E3779B1u + 0x7F4A7C15u;
    h ^= h >> 15;
    h = (h ^ b) * 0x85EBCA6Bu;
    h ^= h >> 13;
    h = (h ^ c) * 0xC2B2AE35u;
    h ^= h >> 16;
    h *= 0x27D4EB2Fu;
    h ^= h >> 15;
    return h;
}

/* the model block -> polys[]; returns its size in bytes, 0 if it is not what this file expects */
static int parse(const u8 *b)
{
    const u8 *p = b;
    poly_count = 0;
    for (int group = 0; group < 4; group++) {   /* flat triangles, flat quads, gouraud triangles, gouraud quads */
        u32 count;
        memcpy(&count, p, 4);
        p += 4;
        int nv = (group & 1) ? 4 : 3, gour = group >= 2;
        if (count > MAXP) return 0;
        for (u32 k = 0; k < count; k++) {
            if (poly_count >= MAXP) return 0;
            Poly *q = &polys[poly_count++];
            memcpy(&q->clut, p, 2);
            memcpy(&q->tpage, p + 2, 2);
            memcpy(&q->col[0], p + 4, 4);
            q->cmd = p[7];
            q->nv = (u8)nv;
            q->gour = (u8)gour;
            if (((q->cmd & 8) != 0) != (nv == 4) || ((q->cmd & 0x10) != 0) != gour || (q->cmd & 0xE4) != 0x24)
                return 0;
            p += 8;
            for (int j = 1; j < nv; j++) {
                if (gour) {
                    memcpy(&q->col[j], p, 4);
                    p += 4;
                } else q->col[j] = q->col[0];
            }
            for (int j = 0; j < nv; j++) {
                memcpy(&q->v[j], p, 8);
                p += 8;
                if (q->v[j].x < -4000 || q->v[j].x > 4000) return 0;
            }
        }
    }
    return (int)(p - b);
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

/* the free vertical edges of front-facing polygons whose polygon lies inwards (side -1: to the right of the edge,
   +1: to its left), on the line x that carries the most of them; returns the count, *xs = that line */
static int find_end(int side, Seg *out, int *xs)
{
    static struct { s16 x; Seg s; } cand[256];
    int cand_count = 0;
    for (int i = 0; i < poly_count; i++) {
        const Poly *p = &polys[i];
        if (p->cmd & 2) continue;                                         /* the translucent shading layer */
        const u8 *ring = p->nv == 4 ? RING4 : RING3;
        s32 ax = p->v[1].x - p->v[0].x, ay = p->v[1].y - p->v[0].y, az = p->v[1].z - p->v[0].z;
        s32 bx = p->v[2].x - p->v[0].x, by = p->v[2].y - p->v[0].y, bz = p->v[2].z - p->v[0].z;
        s32 nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx;
        nx = nx < 0 ? -nx : nx;
        ny = ny < 0 ? -ny : ny;
        nz = nz < 0 ? -nz : nz;
        if (nz < nx || nz < ny) continue;                                 /* not facing the viewer */
        for (int e = 0; e < p->nv; e++) {
            const Vx *a = &p->v[ring[e]], *b = &p->v[ring[(e + 1) % p->nv]];
            int dy = b->y - a->y, dz = b->z - a->z, ok = 1, used = 0;
            dy = dy < 0 ? -dy : dy;
            dz = dz < 0 ? -dz : dz;
            if (a->x != b->x || dy < 8 || 2 * dz > dy) continue;
            for (int k = 0; k < p->nv && ok; k++) {
                const Vx *o = &p->v[k];
                if (o == a || o == b) continue;
                if ((o->x - a->x) * side >= 0) ok = 0;                    /* the polygon must lie inwards of the edge */
            }
            if (!ok) continue;
            for (int k = 0; k < poly_count && !used; k++) {
                const Poly *q = &polys[k];
                if (q != p && !(q->cmd & 2) && has_vertex(q, a) && has_vertex(q, b)) used = 1;
            }
            if (used || cand_count >= 256) continue;
            cand[cand_count].x = a->x;
            if (a->y < b->y) {
                cand[cand_count].s.y0 = a->y;
                cand[cand_count].s.z0 = a->z;
                cand[cand_count].s.y1 = b->y;
                cand[cand_count].s.z1 = b->z;
            }
            else {
                cand[cand_count].s.y0 = b->y;
                cand[cand_count].s.z0 = b->z;
                cand[cand_count].s.y1 = a->y;
                cand[cand_count].s.z1 = a->z;
            }
            cand[cand_count].s.poly = i;
            cand_count++;
        }
    }
    /* the line x with the longest edges in all (on a tie, the outer one) */
    int best = 0, bx = 0, n = 0;
    for (int i = 0; i < cand_count; i++) {
        int sum = 0;
        for (int k = 0; k < cand_count; k++)
            if (cand[k].x == cand[i].x) sum += cand[k].s.y1 - cand[k].s.y0;
        if (sum > best || (sum == best && (cand[i].x - bx) * side > 0)) {
            best = sum;
            bx = cand[i].x;
        }
    }
    for (int i = 0; i < cand_count && n < MAXS; i++)
        if (cand[i].x == bx) out[n++] = cand[i].s;
    for (int i = 1; i < n; i++) {                                         /* top to bottom */
        Seg t = out[i];
        int k = i;
        while (k > 0 && out[k - 1].y0 > t.y0) {
            out[k] = out[k - 1];
            k--;
        }
        out[k] = t;
    }
    *xs = bx;
    return n;
}

typedef struct { s16 x, y, z; } P3;

/* two edges, one under the other, of the same wall: they meet, at the same depth (s13's left end is the front wall
   above and the room's back wall, 90 units behind, below) */
static int same_run(const Seg *a, const Seg *b)
{
    int dz = a->z1 - b->z0;
    return a->y1 == b->y0 && dz > -24 && dz < 24;
}
/* how far a row line may move: a quarter of the shorter row next to it, 0 at a line only one edge ends on */
static int row_amp(const Seg *sg, int ns, int y)
{
    int up = 0, dn = 0;
    for (int i = 0; i < ns; i++) {
        if (sg[i].y1 == y) up = sg[i].y1 - sg[i].y0;
        if (sg[i].y0 == y) dn = sg[i].y1 - sg[i].y0;
    }
    if (!up || !dn) return 0;
    for (int i = 0; i + 1 < ns; i++)
        if (sg[i].y1 == y && sg[i + 1].y0 == y && !same_run(&sg[i], &sg[i + 1])) return 0;
    int a = (up < dn ? up : dn) / 4;
    return a > JY ? JY : a;
}
/* the grid vertex of row height y (depth z) on column line j outwards of the end xs: line 0 is the end itself, the
   others moved by a hash (up to JX along x, amp along y) */
static P3 grid(int xs, int side, int y, int z, int j, int amp)
{
    P3 r;
    r.x = (s16)xs;
    r.y = (s16)y;
    r.z = (s16)z;
    if (j > 0) {
        u32 h = hsh((u32)(y + 4096), (u32)j, (u32)(side + 2));
        int jx = (int)(h & 0xFF) % (2 * JX + 1) - JX;
        int jy = amp ? (int)((h >> 8) & 0xFF) % (2 * amp + 1) - amp : 0;
        r.x = (s16)(xs + side * (j * COLW + jx));
        r.y = (s16)(y + jy);
    }
    return r;
}

/* a polygon of the wall's end near edge k to take a colour from: at most two edges up or down the same unbroken run
   (the light changes along the wall, and a model can hold two rooms, one above the other, in different tints) */
static int near_seg(const Seg *sg, int ns, int k, u32 h)
{
    int lo = k, hi = k;
    while (lo > 0 && same_run(&sg[lo - 1], &sg[lo])) lo--;
    while (hi < ns - 1 && same_run(&sg[hi], &sg[hi + 1])) hi++;
    int i = k + (int)(h % 5u) - 2;
    return i < lo ? lo : i > hi ? hi : i;
}

/* one facet: nv vertices (a quad in strip order), the colour and kind of polygon src, its own piece of the tile */
/* (tile_of, below: the UV box u0, u1, v0, v1 the polygons of tex's page and palette use; 0 when it is too small) */
static int tile_of(const Poly *tex, int *tile)
{
    tile[0] = 255;
    tile[1] = 0;
    tile[2] = 255;
    tile[3] = 0;
    for (int i = 0; i < poly_count; i++) {
        if (polys[i].tpage != tex->tpage || polys[i].clut != tex->clut) continue;
        for (int j = 0; j < polys[i].nv; j++) {
            int u = polys[i].v[j].u, v = polys[i].v[j].v;
            tile[0] = u < tile[0] ? u : tile[0];
            tile[1] = u > tile[1] ? u : tile[1];
            tile[2] = v < tile[2] ? v : tile[2];
            tile[3] = v > tile[3] ? v : tile[3];
        }
    }
    return tile[1] - tile[0] >= 16 && tile[3] - tile[2] >= 16;
}
/* Adds one new polygon with the texture and light of an existing one. */
static void facet(const P3 *v, int nv, const Poly *src, const Poly *tex, const int *tile, int ref, u32 seed)
{
    int own_tile[4];
    /* the stone of the polygon the colour is from */
    if ((src->tpage != tex->tpage || src->clut != tex->clut) && tile_of(src, own_tile)) {
        tex = src;
        tile = own_tile;
    }
    P3 q[4];
    int x0 = 32767, x1 = -32768, y0 = 32767, y1 = -32768, level = 1;
    for (int i = 1; i < nv; i++)
        if (v[i].y != v[0].y) level = 0;
    for (int i = 0; i < nv; i++) {
        q[i] = v[i];
        if (level) q[i].y = v[i].z;         /* a level facet: the texture runs along its depth */
        x0 = q[i].x < x0 ? q[i].x : x0;
        x1 = q[i].x > x1 ? q[i].x : x1;
        y0 = q[i].y < y0 ? q[i].y : y0;
        y1 = q[i].y > y1 ? q[i].y : y1;
    }
    if (!level) {   /* the winding of the model's wall polygons (NCLIP's sign) */
        s32 cr = (s32)(q[1].x - q[0].x) * (q[2].y - q[0].y) - (s32)(q[1].y - q[0].y) * (q[2].x - q[0].x);
        if ((cr < 0) != (ref < 0)) {
            if (nv == 3) {
                P3 t = q[1];
                q[1] = q[2];
                q[2] = t;
            }
            else {
                P3 t = q[0];
                q[0] = q[1];
                q[1] = t;
                t = q[2];
                q[2] = q[3];
                q[3] = t;
            }
        }
    }
    /* the texture: 9 texels per 16 units, a piece of the tile picked by a hash; turned a quarter or not by the seed,
       unless only the other way fits */
    int tu = tile[1] - tile[0], tv = tile[3] - tile[2];
    int sx = (x1 - x0) * 9 / 16, sy = (y1 - y0) * 9 / 16;
    int turn = (int)((seed >> 4) & 1);
    if (!turn && (sx > tu || sy > tv) && sy <= tu && sx <= tv) turn = 1;
    if (turn && (sy > tu || sx > tv)) turn = 0;
    int su = turn ? sy : sx, sv = turn ? sx : sy;
    su = su > tu ? tu : su;
    sv = sv > tv ? tv : sv;
    u32 hu = hsh(seed, 11, (u32)(x0 + 4096));
    u32 hv = hsh(seed, 23, (u32)(y0 + 4096));
    int ub = tile[0] + (int)(hu % (u32)(tu - su + 1)), vb = tile[2] + (int)(hv % (u32)(tv - sv + 1));
    int gour = src->gour;
    u8 *pkt;
    if (nv == 3) {
        if (gour) {
            if (g3 >= MAXN) return;
            pkt = gt3[g3++];
        } else {
            if (n3 >= MAXN) return;
            pkt = ft3[n3++];
        }
    }
    else {
        if (gour) {
            if (g4 >= MAXN) return;
            pkt = gt4[g4++];
        } else {
            if (n4 >= MAXN) return;
            pkt = ft4[n4++];
        }
    }
    u32 col = src->col[0] & 0xFFFFFF;
    u32 w0 = col | ((u32)(0x24 | (src->cmd & 1) | (gour ? 0x10 : 0) | (nv == 4 ? 8 : 0)) << 24);
    memcpy(pkt, &tex->clut, 2);
    memcpy(pkt + 2, &tex->tpage, 2);
    memcpy(pkt + 4, &w0, 4);
    pkt += 8;
    if (gour)
        for (int i = 1; i < nv; i++) {
            memcpy(pkt, &col, 4);
            pkt += 4;
        }
    for (int i = 0; i < nv; i++) {
        Vx o;
        int du = ((turn ? q[i].y - y0 : q[i].x - x0) * 9) / 16,
            dv = ((turn ? q[i].x - x0 : q[i].y - y0) * 9) / 16;
        du = du > su ? su : du;
        dv = dv > sv ? sv : dv;
        o.x = q[i].x;
        o.y = level ? v[i].y : q[i].y;
        o.z = q[i].z;
        o.u = (u8)(ub + du);
        o.v = (u8)(vb + dv);
        memcpy(pkt, &o, 8);
        pkt += 8;
    }
}

/* a cut corner: the end line stops short of the model's top or bottom (end -1 / 1) and a free slanting edge of a
   front-facing polygon goes from there inwards to that height (s13's back wall, bottom left: a hole in the 4:3
   picture too).  The line is carried on to the model's height (one more edge, out[ns]) and c[] is the corner. */
static int cut_corner(int side, int end, int xs, Seg *sg, int ns, P3 *c)
{
    int ext = end < 0 ? 32767 : -32768;                  /* the model's top (end -1) or bottom (end 1) */
    for (int i = 0; i < poly_count; i++)
        for (int j = 0; j < polys[i].nv; j++)
            if (!(polys[i].cmd & 2))
                ext = end < 0 ? (polys[i].v[j].y < ext ? polys[i].v[j].y : ext)
                              : (polys[i].v[j].y > ext ? polys[i].v[j].y : ext);
    int ya = end < 0 ? sg[0].y0 : sg[ns - 1].y1, za = end < 0 ? sg[0].z0 : sg[ns - 1].z1;
    if ((ext - ya) * end < 8 || ns >= MAXS) return 0;
    for (int i = 0; i < poly_count; i++) {
        const Poly *p = &polys[i];
        if (p->cmd & 2) continue;
        const u8 *ring = p->nv == 4 ? RING4 : RING3;
        s32 ax = p->v[1].x - p->v[0].x, ay = p->v[1].y - p->v[0].y, az = p->v[1].z - p->v[0].z;
        s32 bx = p->v[2].x - p->v[0].x, by = p->v[2].y - p->v[0].y, bz = p->v[2].z - p->v[0].z;
        s32 nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx;
        nx = nx < 0 ? -nx : nx;
        ny = ny < 0 ? -ny : ny;
        nz = nz < 0 ? -nz : nz;
        if (nz < nx || nz < ny) continue;
        for (int e = 0; e < p->nv; e++) {
            const Vx *a = &p->v[ring[e]], *b = &p->v[ring[(e + 1) % p->nv]];
            int used = 0;
            if (b->x == xs && b->y == ya) {
                const Vx *t = a;
                a = b;
                b = t;
            }
            if (a->x != xs || a->y != ya || a->z != za || b->y != ext || (b->x - xs) * side >= 0) continue;
            for (int k = 0; k < poly_count && !used; k++) {
                const Poly *q = &polys[k];
                if (q != p && !(q->cmd & 2) && has_vertex(q, a) && has_vertex(q, b)) used = 1;
            }
            if (used) continue;
            Seg *added = &sg[ns];
            if (end < 0) {
                for (int k = ns; k > 0; k--) sg[k] = sg[k - 1];
                added = &sg[0];
                added->y0 = b->y;
                added->z0 = b->z;
                added->y1 = a->y;
                added->z1 = a->z;
            }
            else {
                added->y0 = a->y;
                added->z0 = a->z;
                added->y1 = b->y;
                added->z1 = b->z;
            }
            added->poly = i;
            c[0].x = a->x;
            c[0].y = a->y;
            c[0].z = a->z;
            c[1].x = b->x;
            c[1].y = b->y;
            c[1].z = b->z;
            c[2].x = (s16)xs;
            c[2].y = b->y;
            c[2].z = b->z;
            return 1;
        }
    }
    return 0;
}

/* --zoom-out: the wall carried on over the model's top (the 4:3 frame's camera stops at it; the zoomed frame showed a
   black band there when Tombi jumps).  tops[]: the free edges along the model's top height, the model's own and
   the ones of the columns build_side made; from each the wall goes on up in its plane as TOPR rows of facets, the vertices
   moved by a hash of their x (neighbours share them). */
#define TOPR 2
#define MAXT 96
typedef struct { P3 a, b; int poly; } Top;               /* a left of b */
static Top tops[MAXT];
static int top_count;
/* Height of the highest point of the room's model. */
static int model_top(void)
{
    int y = 32767;
    for (int i = 0; i < poly_count; i++)
        for (int j = 0; j < polys[i].nv; j++)
            if (!(polys[i].cmd & 2) && polys[i].v[j].y < y) y = polys[i].v[j].y;
    return y;
}
/* Adds an edge to the list of the model's top edges. */
static void add_top(P3 a, P3 b, int poly)
{
    if (top_count >= MAXT || a.x == b.x) return;
    tops[top_count].a = a.x < b.x ? a : b;
    tops[top_count].b = a.x < b.x ? b : a;
    tops[top_count++].poly = poly;
}
/* Position of a vertex some rows above a top edge, with a little variation. */
static P3 top_vertex(const P3 *e, int row)
{
    P3 r = *e;
    if (row > 0) {
        u32 h = hsh((u32)(e->x + 4096), (u32)row, 5);
        r.x = (s16)(e->x + (int)(h & 0xFF) % (2 * JX + 1) - JX);
        r.y = (s16)(e->y - row * COLW + (int)((h >> 8) & 0xFF) % (2 * JY + 1) - JY);
    }
    return r;
}
/* Builds the rows of rock above the model's top edges. */
static void build_top(void)
{
    int y = model_top(), own = top_count, tile[4];
    for (int i = 0; i < poly_count; i++) {
        const Poly *p = &polys[i];
        if (p->cmd & 2) continue;
        const u8 *ring = p->nv == 4 ? RING4 : RING3;
        for (int e = 0; e < p->nv; e++) {
            const Vx *a = &p->v[ring[e]], *b = &p->v[ring[(e + 1) % p->nv]];
            int used = 0, dx = b->x - a->x, dz = b->z - a->z;
            if (a->y != y || b->y != y || 2 * (dz < 0 ? -dz : dz) > (dx < 0 ? -dx : dx)) continue;
            for (int k = 0; k < poly_count && !used; k++)
                if (k != i && !(polys[k].cmd & 2) && has_vertex(&polys[k], a) && has_vertex(&polys[k], b)) used = 1;
            if (used) continue;
            P3 pa = { a->x, a->y, a->z }, pb = { b->x, b->y, b->z };
            add_top(pa, pb, i);
        }
    }
    if (top_count == own) return;                          /* no wall along the model's top */
    for (int k = 0; k < top_count; k++) {
        const Poly *src = &polys[tops[k].poly];
        s32 ref = (s32)(src->v[1].x - src->v[0].x) * (src->v[2].y - src->v[0].y)
                  - (s32)(src->v[1].y - src->v[0].y) * (src->v[2].x - src->v[0].x);
        if (!tile_of(src, tile)) continue;
        for (int row = 0; row < TOPR; row++) {
            P3 v[4] = { top_vertex(&tops[k].a, row + 1), top_vertex(&tops[k].a, row),
                        top_vertex(&tops[k].b, row + 1), top_vertex(&tops[k].b, row) };
            u32 h = hsh((u32)(tops[k].a.x + 4096), (u32)(row + 32), 9);
            /* the first row takes the colour of the polygon it continues, the next one a neighbour's */
            const Poly *c = src;
            if (row) c = &polys[tops[(k + (int)(h % 3u) + top_count - 1) % top_count].poly];
            facet(v, 4, c, src, tile, ref, h);
        }
    }
}

/* one side (-1 left, 1 right) for the camera translation tx / tz, distance h and the frame's half width from the
   camera's axis (half); m: the camera matrix when it is turned, else 0 */
static void build_side(int side, int tx, int tz, int h, int half, const s16 *m)
{
    Seg sg[MAXS];
    int xs, ns = find_end(side, sg, &xs);
    if (ns < 2) return;
    P3 corner[2][3];
    int ncorner = 0, corner_poly[2];
    for (int end = -1; end <= 1; end += 2)
        if (cut_corner(side, end, xs, sg, ns, corner[ncorner])) {
            corner_poly[ncorner++] = sg[end < 0 ? 0 : ns].poly;
            ns++;
        }
    int zmax = -32768, tile[4];
    const Poly *tex = &polys[sg[0].poly];
    for (int i = 0; i < ns; i++) {
        zmax = sg[i].z0 > zmax ? sg[i].z0 : zmax;
        zmax = sg[i].z1 > zmax ? sg[i].z1 : zmax;
    }
    if (!tile_of(tex, tile) || zmax + tz < 64) return;
    /* the frame's edge at the wall's depth, from the camera's axis; the wall's end, from the same */
    int need = (half + 2) * (zmax + tz) / h + 2 - (xs + tx) * side, ncol;
    if (!m) {
        if (need <= 0) return;
        ncol = (need + JX + COLW - 1) / COLW;
        if (ncol > MAXCOL) ncol = MAXCOL;
    } else {
        /* a turned camera: the columns it takes until the outer line (less its jitter) is past the frame's edge at
           both depths and both heights of the end; none when the end itself is */
        int zmin = zmax, y0 = sg[0].y0, y1 = sg[0].y1;
        for (int i = 0; i < ns; i++) {
            y0 = sg[i].y0 < y0 ? sg[i].y0 : y0;
            y1 = sg[i].y1 > y1 ? sg[i].y1 : y1;
            zmin = sg[i].z0 < zmin ? sg[i].z0 : zmin;
            zmin = sg[i].z1 < zmin ? sg[i].z1 : zmin;
        }
        for (ncol = 0; ncol <= MAXCOL; ncol++) {
            int x = xs + side * (ncol ? ncol * COLW - JX : -2), past = 1;
            for (int k = 0; k < 4; k++) {
                int z = k & 1 ? zmax : zmin, y = k & 2 ? y1 : y0;
                s32 cx = (m[0] * x + m[1] * y + m[2] * z) / 4096 + tx, cz = (m[6] * x + m[7] * y + m[8] * z) / 4096 + tz;
                if (cz < 64) return;
                if (cx * side * h < (half + 2) * cz) past = 0;
            }
            if (past) break;
        }
        if (!ncol) return;
        if (ncol > MAXCOL) ncol = MAXCOL;
        need = ncol * COLW - JX;
    }
    int before = n3 + n4 + g3 + g4, ytop = model_top();
    for (int k = 0; k < ncorner; k++) {
        const Poly *own = &polys[corner_poly[k]];
        s32 ref = (s32)(own->v[1].x - own->v[0].x) * (own->v[2].y - own->v[0].y)
                  - (s32)(own->v[1].y - own->v[0].y) * (own->v[2].x - own->v[0].x);
        facet(corner[k], 3, own, tex, tile, ref, hsh((u32)(corner[k][0].y + 4096), 5, (u32)(side + 2)));
    }
    for (int k = 0; k < ns; k++) {
        const Seg *s = &sg[k];
        const Poly *own = &polys[s->poly];
        s32 ref = (s32)(own->v[1].x - own->v[0].x) * (own->v[2].y - own->v[0].y)
                  - (s32)(own->v[1].y - own->v[0].y) * (own->v[2].x - own->v[0].x);
        int a0 = row_amp(sg, ns, s->y0), a1 = row_amp(sg, ns, s->y1);
        for (int j = 0; j < ncol; j++) {
            P3 p00 = grid(xs, side, s->y0, s->z0, j, a0), p10 = grid(xs, side, s->y1, s->z1, j, a1);
            P3 p01 = grid(xs, side, s->y0, s->z0, j + 1, a0), p11 = grid(xs, side, s->y1, s->z1, j + 1, a1);
            u32 hc = hsh((u32)(s->y0 + 4096), (u32)(j + 64), (u32)(side + 2));
            u32 h1 = hsh(hc, 1, 77);
            u32 h2 = hsh(hc, 2, 91);
            /* the facet on the cell's inner line */
            const Poly *c1 = j == 0 ? own : &polys[sg[near_seg(sg, ns, k, h1)].poly];
            const Poly *c2 = &polys[sg[near_seg(sg, ns, k, h2)].poly];
            if (k == 0 && s->y0 == ytop) add_top(p00, p01, (int)(c1 - polys));
            int kind = (int)(hc & 3);                    /* 0, 1: a quad; 2, 3: two triangles, cut either way */
            P3 v[4];
            if (kind < 2) {
                v[0] = p00;
                v[1] = p10;
                v[2] = p01;
                v[3] = p11;
                facet(v, 4, c1, tex, tile, ref, hc);
            }
            else if (kind == 2) {
                v[0] = p00;
                v[1] = p10;
                v[2] = p11;
                facet(v, 3, c1, tex, tile, ref, hc);
                v[0] = p00;
                v[1] = p11;
                v[2] = p01;
                facet(v, 3, c2, tex, tile, ref, h2);
            } else {
                v[0] = p00;
                v[1] = p10;
                v[2] = p01;
                facet(v, 3, c1, tex, tile, ref, hc);
                v[0] = p10;
                v[1] = p11;
                v[2] = p01;
                facet(v, 3, c2, tex, tile, ref, h2);
            }
        }
    }
    /* where the front wall ends over a deeper one (s13, left): the underside between the two; without it the camera, lower
       than that, saw a black strip there.  Colour and stone: the model's own underside at the end line */
    for (int k = 0; k + 1 < ns; k++) {
        const Seg *up = &sg[k], *dn = &sg[k + 1];
        const Poly *own = 0;
        if (up->y1 != dn->y0 || same_run(up, dn) || up->z1 >= dn->z0) continue;
        for (int i = 0; i < poly_count && !own; i++) {
            const Poly *p = &polys[i];
            int at = 0, back = 0;
            if (p->cmd & 2) continue;
            for (int j = 0; j < p->nv; j++) {
                if (p->v[j].x != xs || p->v[j].y != up->y1) continue;
                if (p->v[j].z == up->z1) at = 1;
                else if (p->v[j].z > up->z1) back = 1;
            }
            if (at && back) own = p;
        }
        if (!own) continue;
        for (int j = 0; j < ncol; j++) {
            P3 in_back = grid(xs, side, dn->y0, dn->z0, j, 0), out_back = grid(xs, side, dn->y0, dn->z0, j + 1, 0);
            P3 in_front = grid(xs, side, up->y1, up->z1, j, 0), out_front = grid(xs, side, up->y1, up->z1, j + 1, 0);
            P3 v[4] = { side < 0 ? in_back : out_back, side < 0 ? out_back : in_back,
                        side < 0 ? in_front : out_front, side < 0 ? out_front : in_front };
            facet(v, 4, own, own, tile, 0, hsh((u32)(up->y1 + 4096), (u32)(j + 200), (u32)(side + 2)));
        }
    }
    if (port_verbose)
        port_printf("[port] ws room3d: %s end x %d, %d edges, wall z %d, %d units to cover, %d columns, %d facets "
                    "(tile u %d..%d v %d..%d)\n",
                    side < 0 ? "left" : "right", xs, ns, zmax, need, ncol, n3 + n4 + g3 + g4 - before, tile[0],
                    tile[1], tile[2], tile[3]);
}

/* called from port_ws_area_model_link with the game's block list of this frame (list[3] = count, u32 pointers from
   +4, room for 88) and the area model's table */
static void blocks(char *list, const u8 *tbl, int area, int section);
/* Adds the room's extra pieces to the list of blocks to draw. */
void port_ws_room3d_blocks(char *list, const u8 *tbl, int area, int section)
{
    if (ws_heap_failed) return;
    ws_on_room(room3d_reset);
    blocks(list, tbl, area, section);
    ws_free(WS_GEN);
}
/* Builds and adds the extra pieces of the current 3D room. */
static void blocks(char *list, const u8 *tbl, int area, int section)
{
    if (!port_ws_cull || !tbl || !room_enabled(area, section)) return;
    if (tbl[0] != 1 || (u8)list[3] != 1) return;                           /* these rooms: one block, the whole room */
    s32 off;
    memcpy(&off, tbl + 4, 4);
    const u8 *block = tbl + off;
    if (((u32 *)list)[1] != (u32)(unsigned long)block) return;
    /* the camera: VIEW_CAMERA (scratchpad 0xC0, MATRIX: m[3][3] s16, t[3] s32 at +0x14): unrotated or turned a little */
    const u8 *cam = (const u8 *)PORT_SPAD(0xC0);
    s16 m[9];
    s32 t[3];
    memcpy(m, cam, 18);
    memcpy(t, cam + 0x14, 12);
    int turned = 0;
    for (int i = 0; i < 9; i++)
        if (m[i] != ((i % 4) ? 0 : 4096)) turned = 1;
    /* turned: s14 up to a few degrees about Y; every room about X while Up is held, or L1 / R1 with up / down */
    if (turned && (m[0] < 3000 || m[4] < 3000 || m[8] < 3000)) return;
    int h = (int)(u16)port_gte_cfc2(26), ofx = (int)((s32)port_gte_cfc2(24) >> 16);
    if (h < 64 || h > 4096) h = 544;
    if (ofx < 0 || ofx > 320) ofx = 160;
    if (!ws_need(WS_ROOM, ROOM_TABS, WS_NT(ROOM_TABS))) return;
    int size = parse(block);
    if (!size) return;
    /* the frame key: the model's bytes, the strip width and the camera */
    u32 key = 2166136261u;
    for (int i = 0; i < size; i++) key = (key ^ block[i]) * 16777619u;
    key = hsh(key, (u32)port_ws_cull, (u32)t[0]);
    key = hsh(key, (u32)t[2], (u32)(h * 512 + ofx));
    if (port_zoom_top > 0) key = hsh(key, 3, 3);
    if (turned)
        for (int i = 0; i < 9; i += 3) key = hsh(key, (u32)(u16)m[i] << 16 | (u16)m[i + 1], (u32)(u16)m[i + 2]);
    if (!have_key || key != cur_key) {
        if (!ws_need(WS_GEN, GEN_TABS, WS_NT(GEN_TABS))) return;
        have_key = 1;
        cur_key = key;
        n3 = n4 = g3 = g4 = 0;
        top_count = 0;
        build_side(-1, t[0], t[2], h, ofx + port_ws_cull, turned ? m : 0);
        build_side(1, t[0], t[2], h, 320 - ofx + port_ws_cull, turned ? m : 0);
        if (port_zoom_top > 0) build_top();
        /* the block: the four kinds, each a count and its packets, then 16 zero bytes */
        u8 *dst = blk;
        u32 n;
        n = (u32)n3;
        memcpy(dst, &n, 4);
        dst += 4;
        memcpy(dst, ft3, (size_t)n3 * 32);
        dst += n3 * 32;
        n = (u32)n4;
        memcpy(dst, &n, 4);
        dst += 4;
        memcpy(dst, ft4, (size_t)n4 * 40);
        dst += n4 * 40;
        n = (u32)g3;
        memcpy(dst, &n, 4);
        dst += 4;
        memcpy(dst, gt3, (size_t)g3 * 40);
        dst += g3 * 40;
        n = (u32)g4;
        memcpy(dst, &n, 4);
        dst += 4;
        memcpy(dst, gt4, (size_t)g4 * 52);
        dst += g4 * 52;
        memset(dst, 0, 16);
        blk_polys = n3 + n4 + g3 + g4;
    }
    if (!blk_polys) return;
    ((u32 *)list)[2] = (u32)(unsigned long)blk;
    list[3] = 2;
}
