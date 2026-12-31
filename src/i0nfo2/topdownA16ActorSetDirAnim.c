// FUNC 800f2d50 116 I0NFO2
// MATCHING 800f2d50 116
#include "TOBJ.H"
#include "raw7.h"
extern void AnimJump(TObj *o, int n);
extern void **TOPDOWN_A16_ACTOR_ANIMS[][3];

/* Sets an animation of the character by the side it faces. */
void topdownA16ActorSetDirAnim(TObj *o, int i, short n)
{
    short f = o->animFrame + i;
    o->anim = TOPDOWN_A16_ACTOR_ANIMS[o->subtype][0][f];
    AnimJump(o, n);
    S16(o, 0xD2) = f;
}
