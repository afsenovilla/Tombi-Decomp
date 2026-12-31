// FUNC 800ecb88 116 I0NFO3
// MATCHING 800ecb88 116
#include "TOBJ.H"
#include "raw7.h"
extern void AnimJump(TObj *o, int n);
extern void **TUNNEL_ACTOR_ANIMS[][3];

/* Sets an animation of the character by the side it faces. No caller found. */
void tunnelActorSetScriptAnim(TObj *o, int i, short n)
{
    short f = o->animFrame + i;
    o->anim = TUNNEL_ACTOR_ANIMS[o->subtype][0][f];
    AnimJump(o, n);
    S16(o, 0xD2) = f;
}
