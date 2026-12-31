// FUNC 800ecbbc 80 I0NFO
// MATCHING 800ecbbc 80
#include "TOBJ.H"
extern void AnimJump(TObj *o, int n);
extern void **OVERHEAD_ACTOR_ANIMS[][3];

/* Sets the animation that a scene script asks for. */
void overheadActorSetScriptAnim(TObj *o)
{
    o->anim = OVERHEAD_ACTOR_ANIMS[o->subtype][0][o->w74];
    AnimJump(o, o->w76);
}
