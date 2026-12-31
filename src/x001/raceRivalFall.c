// FUNC 80130f4c 336 X001
// MATCHING 80130f4c 336
#include "spad.h"
#include "TOBJ.H"

extern short FUN_80040278(TObj *, short, short); /* TileCollideAt */
extern int AnimAdvance(TObj *);

/* Handles the landing on the ground. */
static __inline__ int land(TObj *o)
{
    if (FUN_80040278(o, o->h->p.whole, o->y.p.whole + 0x10)) {
        o->d84 = (-SPAD.s27e << 2) & 0xff;
        return 1;
    }
    return 0;
}

/* The race rival falls and lands. */
void raceRivalFall(TObj *o)
{
    switch (o->state) {
    case 0:
        o->wb6 = 0;
        o->velV = 0;
        o->state++;
        break;
    case 1:
        o->d8c += 8;
        if (o->d8c > 0x100) {
            o->d8c = 0;
            o->state++;
        }
    case 2:
        AnimAdvance(o);
        o->velV += 0x30;
        if (o->velV > 0x400) {
            o->velV = 0x400;
        }
        o->y.raw += o->velV << 8;
        if (land(o)) {
            o->step = 1;
            o->state = 0;
            o->animFrame = 1;
        }
        break;
    }
}
