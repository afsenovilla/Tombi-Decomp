// FUNC 80130dc4 392 X001
// MATCHING 80130dc4 392
#include "spad.h"
#include "TOBJ.H"

extern char D_80077D3C[];
extern void AnimAdvance(TObj *);
extern void applyAnimVelocityX(TObj *, unsigned short);
extern short probeWallAt(TObj *, short, short, short);
extern short probeCollisionAtDepthA(TObj *, short, short);

/* The race rival climbs up a wall of the course. */
void raceRivalTurn(TObj *o)
{
    short d;

    switch (o->state) {
    case 0:
        o->movetab = D_80077D3C;
        o->wb6 = 1;
        o->state++;
    case 1:
        AnimAdvance(o);
        if (o->y.p.whole < -0x5d5 && o->h->p.whole < 0x725) {
            o->step = 4;
            o->state = 0;
            break;
        }
        applyAnimVelocityX(o, 1 - o->animFrame);
        o->y.p.whole -= 3;
        d = 0x10;
        if (o->animFrame & 1) d = -0x10;
        if (probeWallAt(o, o->h->p.whole + d, o->y.p.whole, o->animFrame)) {
            o->step = 2;
            o->state = 0;
            o->wb0 = 1;
        } else if (probeCollisionAtDepthA(o, o->h->p.whole, o->y.p.whole - 0x10)) {
            o->d8c = (-SPAD.s27e * 4 + 0x80) & 0xff;
        } else {
            o->step = 2;
            o->state = 0;
            o->wb0 = 0;
        }
        break;
    }
}
