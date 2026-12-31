// FUNC 80129e14 252 X004
// MATCHING 80129e14 252
#include "gcd.h"
#include "TOBJ.H"

/* Moves the character towards its target in X. */
static __inline__ void moveh(TObj *o, short v)
{
    Fix16 *h;
    short x;
    short t;

    h = o->h; t = o->velX; x = h->p.whole;
    if (x < t) {
        if (x + v < t) h->p.whole = x + v;
        else { h->p.whole = t; o->velH = 0; }
    } else if (x - v <= t) {
        h->p.whole = t; o->velH = 0;
    } else {
        h->p.whole = x - v;
    }
}

/* Moves the character towards its target in height. */
static __inline__ void movey(TObj *o, short v)
{
    short y;
    short t;

    y = o->y.p.whole; t = o->velY;
    if (y - v <= t) {
        o->y.p.whole = t;
        o->velV = 0;
    } else {
        o->y.p.whole = y - v;
    }
}

/* Moves the character of the painting room to their next place. */
void paintingSlotHintNpcMoveTo(TObj *o)
{
    if (*(int *)&o->velH == 0) return;
    if (o->velH) moveh(o, o->velH);
    if (o->velV) movey(o, o->velV);
    if (o->d->p.whole < 0x1c) o->d->p.whole += 2;
    if (*(int *)&o->velH == 0) GCD.bcf29 = 0;
}
