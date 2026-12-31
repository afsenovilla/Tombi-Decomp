// FUNC 80125994 336 X001
// MATCHING 80125994 336
#include "spad.h"
#include "TOBJ.H"

extern unsigned short *SWINGING_ROPE_HEIGHT_PROFILES[];
extern int resolveHitResultA(TObj *, TObj *);

/* Solid collision of a weapon or thrown object with the swinging rope. */
void swingingRopeObjectCollision(TObj *a, TObj *b)
{
    short dz, n;
    unsigned short t;
    unsigned short *p;

    if (b->active & 4) return;
    if ((unsigned short)(a->d->p.whole - b->d->p.whole + 0x2d) >= 0x5b) return;
    dz = a->y.p.whole - b->y.p.whole;
    t = dz + (b->box2 + a->box2);
    if ((unsigned short)t > a->box3 + b->box3) return;
    n = -dz - 0x18;
    p = SWINGING_ROPE_HEIGHT_PROFILES[b->subtype];
    if (n < 0) n = 0;
    t = p[n >> 3];
    if ((unsigned short)(a->h->p.whole - (b->h->p.whole + t) + (b->box0 + a->box0)) > b->box1 + a->box1) return;
    if (resolveHitResultA(a, b)) b->animFrame = a->animFrame & 1;
    SPAD.s19e = 0;
}
