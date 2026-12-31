// FUNC 800f5618 180 I0NFO2
// MATCHING 800f5618 180
#include "TOBJ.H"
#include "raw7.h"
extern void func_8001FE94(TObj *o, int n); /* AnimJump */
extern void func_8001FEC0(TObj *o); /* AnimAdvance */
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
            func_8001FE94(o, 0);
            S16(o, 0xD2) = f;
        }
        o->state++;
    case 1:
        func_8001FEC0(o);
        break;
    }
}
