// FUNC 800f5618 180 I0NFO2
// MATCHING 800f5618 180
#include "TOBJ.H"
#include "raw7.h"
extern void AnimJump(TObj *o, int n);
extern void AnimAdvance(TObj *o);
extern void **TOPDOWN_A19_ACTOR_ANIMS[][3];

/* The character stands still, facing one side. No caller found. */
void topdownA19ActorIdleStep(TObj *o)
{
    short f;
    switch (o->state) {
    case 0:
        f = o->animFrame;
        if (f != U16(o, 0xD2)) {
            o->anim = TOPDOWN_A19_ACTOR_ANIMS[o->subtype][0][f];
            AnimJump(o, 0);
            S16(o, 0xD2) = f;
        }
        o->state++;
    case 1:
        AnimAdvance(o);
        break;
    }
}
