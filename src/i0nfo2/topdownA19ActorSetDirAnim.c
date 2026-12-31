// FUNC 800f5590 136 I0NFO2
// MATCHING 800f5590 136
#include "TOBJ.H"
#include "raw7.h"
extern void AnimJump(TObj *o, int n);
extern void **TOPDOWN_A19_ACTOR_ANIMS[][3];

/* Sets an animation of the character by the side it faces. */
void topdownA19ActorSetDirAnim(TObj *o, int i, short n)
{
    short f = o->animFrame + i;
    if (f != U16(o, 0xD2)) {
        o->anim = TOPDOWN_A19_ACTOR_ANIMS[o->subtype][0][f];
        AnimJump(o, n);
        S16(o, 0xD2) = f;
    }
}
