/* The joins between the parts of a turned and scaled sprite (docs/PORT.md "Joins of the turned sprites").
 *
 * drawObjectSpriteRotScaled (the balloon canopies of the Forest of 100 Flowers, ...) draws a sprite of several parts
 * and rounds the corners of each part on its own: every part starts a pixel and a half early, but its right and bottom
 * edges may still fall up to a pixel short of the next part.  At the PS1's resolution that is a pixel of sky now and
 * then; at a higher internal resolution it is a crack along the whole join.
 *
 * Where two parts leave such a gap this lays a strip over it, from the one edge to the other, in the first edge's own
 * texels.  The strips go to the head of the sprite's ordering table entry, so they are drawn before its parts, and
 * where the parts already touch there is none (a part's edge may be opaque beside the other's transparent texels: a
 * strip there would make the outline grow).  The original picture (4:3, internal resolution 1) keeps the original's
 * pixels: nothing runs there. */
#include <stdint.h>
#include <string.h>
#include "port_runtime.h"

typedef unsigned char u8;
typedef short s16;
typedef uint32_t u32;

extern int port_ws_cull, port_internal_res;

typedef struct { s16 x, y; u8 u, v; s16 attr; } Corner;    /* attr: the CLUT (corner 0), the texture page (corner 1) */
typedef struct { u32 tag, code; Corner c[4]; } Ft4;        /* POLY_FT4 */
typedef struct { Ft4 p; int l, t, w, h; } Part;            /* as drawn; its place in the sprite's own units */

#define PARTS 32
static Part part[PARTS];
static int part_n;

/* Starts a new sprite made of several parts. */
void port_seams_begin(void) { part_n = 0; }

/* a part that went into the ordering table: its packet, and fp of the drawer's loop (size at -2, place at 2) */
void port_seams_part(const void *prim, const u8 *fp)
{
    if ((!port_ws_cull && port_internal_res <= 1) || part_n >= PARTS) return;
    Part *q = &part[part_n++];
    memcpy(&q->p, prim, sizeof q->p);
    q->l = (signed char)fp[2];
    q->t = (signed char)fp[3];
    q->w = fp[-2];
    q->h = fp[-1];
}

/* Absolute value. */
static int iabs(int v) { return v < 0 ? -v : v; }
/* Point between two others, rounded. */
static int mix(int a, int b, int n, int d) { return a + ((b - a) * n * 2 + (b < a ? -d : d)) / (d * 2); }

/* the strip from p's edge (its right one, down: its bottom one) to the edge q begins with, between lo and hi in the
   sprite's units; 0: q covers p's edge */
static int strip(Ft4 *s, const Part *p, const Part *q, int down, int lo, int hi)
{
    const Corner *pa = &p->p.c[down ? 2 : 1], *pb = &p->p.c[3], *in = &p->p.c[0];
    const Corner *qa = &q->p.c[0], *qb = &q->p.c[down ? 1 : 2];
    int dx = pa->x - in->x, dy = pa->y - in->y, m = iabs(dx) > iabs(dy) ? iabs(dx) : iabs(dy);
    int p0 = down ? p->l : p->t, pd = down ? p->w : p->h, q0 = down ? q->l : q->t, qd = down ? q->w : q->h;
    /* part of an edge: its ends are rounded again, a pixel more hides that */
    int pin = lo != p0 || hi != p0 + pd, qin = lo != q0 || hi != q0 + qd, open = 0;
    if (!m) return 0;
    *s = p->p;
    for (int k = 0; k < 2; k++) {
        int at = k ? hi : lo, n = at - p0, x = mix(pa->x, pb->x, n, pd), y = mix(pa->y, pb->y, n, pd);
        int ox = mix(qa->x, qb->x, at - q0, qd), oy = mix(qa->y, qb->y, at - q0, qd);
        Corner *c = &s->c[k * 2];
        int past = (ox - x) * dx + (oy - y) * dy;      /* how far q begins past p's edge, times p's length */
        if (past > -m) open = 1;                        /* (less than a pixel over it is not over it everywhere) */
        if (past < 0) ox = x, oy = y;
        c[0].x = (s16)(x - (pin ? mix(0, dx, 1, m) : 0));
        c[0].y = (s16)(y - (pin ? mix(0, dy, 1, m) : 0));
        c[1].x = (s16)(ox + (qin ? mix(0, dx, 1, m) : 0));
        c[1].y = (s16)(oy + (qin ? mix(0, dy, 1, m) : 0));
        c[0].u = c[1].u = (u8)mix(pa->u, pb->u, n, pd);
        c[0].v = c[1].v = (u8)mix(pa->v, pb->v, n, pd);
    }
    return open;
}

/* after the drawer's loop: ot = the ordering table, otz / bias as the drawer's otadd, next = NEXT_PRIM */
void port_seams_end(char *ot, int otz, int bias, char **next)
{
    int at = ((signed char)bias + otz) * 4;
    u32 *head;
    if (part_n < 2) return;
    if (at < 0) at = 0;
    head = (u32 *)(ot + 0x10 + at);
    for (int i = 0; i < part_n; i++)
        for (int j = 0; j < part_n; j++) {
            const Part *p = &part[i], *q = &part[j];
            for (int down = 0; down < 2; down++) {      /* q begins at p's right edge / at its bottom edge */
                int gap = down ? q->t - p->t - p->h : q->l - p->l - p->w;
                int a = down ? p->l : p->t, b = a + (down ? p->w : p->h);
                int c = down ? q->l : q->t, d = c + (down ? q->w : q->h);
                if (i == j || iabs(gap) > 1) continue;
                if (c > a) a = c;
                if (d < b) b = d;
                Ft4 *s = (Ft4 *)*next;
                if (a >= b || !strip(s, p, q, down, a, b)) continue;
                s->tag = *head | 0x9000000;
                *head = (u32)(uintptr_t)s;
                *next += sizeof *s;
            }
        }
    part_n = 0;
}
