// FUNC 80130298 392 X001
// MATCHING 80130298 392
#include "spad.h"
#include "TOBJ.H"

extern void *RACE_RIVAL_ANIMS[];
extern short FUN_80040278(TObj *, short, short); /* TileCollideAt */
extern void AnimLoadDuration(TObj *);

/* Handles the landing on the ground. */
static __inline__ int land(TObj *o)
{
    if (FUN_80040278(o, o->h->p.whole, o->y.p.whole + 0x10)) {
        o->d84 = (-SPAD.s27e << 2) & 0xff;
        return 1;
    }
    return 0;
}

/* The race rival waits for the start of the race. */
void raceRivalWaitStart(TObj *o)
{
    switch (o->state) {
    case 0:
        o->animFrame = 1;
        o->y.p.whole += 4;
        land(o);
        o->state++;
        o->d8c = 0;
        o->wb0 = 0;
        o->wac = 0;
        o->anim = RACE_RIVAL_ANIMS[0];
        AnimLoadDuration(o);
    case 1:
        o->y.p.whole += 4;
        land(o);
        if (o->visible) o->state++;
        break;
    case 2:
        if (o->h->p.whole < (*(short*)((char*)&SPAD.i168 + 2))) {
            o->state = 0;
            o->animFrame = 0;
            o->step++;
        }
        break;
    }
}
