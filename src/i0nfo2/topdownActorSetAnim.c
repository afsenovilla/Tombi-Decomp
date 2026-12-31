// FUNC 800eebe8 84 I0NFO2
// MATCHING 800eebe8 84
#include "TOBJ.H"
extern void AnimJump(TObj *o, int n);
extern void **TOPDOWN_ACTOR_ANIMS[][3];

/* Sets an animation of the character by its number. */
void topdownActorSetAnim(TObj *o, unsigned short i, short n)
{
    o->anim = TOPDOWN_ACTOR_ANIMS[o->subtype][0][i];
    AnimJump(o, n);
}
