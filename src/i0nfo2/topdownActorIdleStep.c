// FUNC 800eecc4 180 I0NFO2
// MATCHING 800eecc4 180
#include "TOBJ.H"
#include "raw7.h"
extern void AnimJump(TObj *o, int n);
extern void AnimAdvance(TObj *o);
extern void **TOPDOWN_ACTOR_ANIMS[][3];

/* The character stands still, facing one side. No caller found. */
void topdownActorIdleStep(TObj *o)
{
    short f;
    switch (o->state) {
    case 0:
        f = o->animFrame;
        if (f != U16(o, 0xD2)) {
            o->anim = TOPDOWN_ACTOR_ANIMS[o->subtype][0][f];
            AnimJump(o, 0);
            S16(o, 0xD2) = f;
        }
        o->state++;
    case 1:
        AnimAdvance(o);
        break;
    }
}
