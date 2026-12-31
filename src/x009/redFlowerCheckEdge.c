// FUNC 80121964 244 X009
// MATCHING 80121964 244
#include "TOBJ.H"

typedef struct { char p0[8]; short w8; short wa; } X;

/* Stops the flower at the edge. */
static __inline__ int snap(TObj *o, short t, short d)
{
    if (d < 5) o->h->p.whole = t;
    return 1;
}

/* Checks the right edge. */
static __inline__ int right(TObj *o, short h, short t)
{
    if (h < t) return snap(o, t, t - h);
    return 0;
}

/* Checks the left edge. */
static __inline__ int left(TObj *o, short h, short t)
{
    if (h > t) return snap(o, t, h - t);
    return 0;
}

/* Turns the red flower back at the edges of its area or platform. */
int redFlowerCheckEdge(TObj *o)
{
    X *x = (X *)((char *)o + 0xb4);
    int r;
    if ((o->subtype & 0x7f) == 0) {
        TObj *p = (TObj *)o->d90;
        if (o->animFrame & 1) {
            o->wbc = p->a.p.whole - p->box0 + 0x14;
        } else {
            *(short *)&o->bbe = p->a.p.whole + (p->box1 - p->box0) - 0x14;
        }
    }
    if (o->animFrame & 1) r = right(o, o->a.p.whole, x->w8);
    else r = left(o, o->a.p.whole, x->wa);
    return r;
}
