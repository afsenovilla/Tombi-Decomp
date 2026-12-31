// FUNC 800f20cc 152 I0NFO2
// MATCHING 800f20cc 152
#include "TOBJ.H"
extern void AnimJump(TObj *o, int n);
extern void AnimAdvance(TObj *o);
extern void **TOPDOWN_A11_ACTOR_ANIMS[][3];

/* The character stands still, facing one side. No caller found. */
void topdownA11ActorIdleStep(TObj *o)
{
    switch (o->state) {
    case 0:
        o->anim = TOPDOWN_A11_ACTOR_ANIMS[o->subtype][0][(short)o->animFrame];
        AnimJump(o, 0);
        o->state++;
    case 1:
        AnimAdvance(o);
        break;
    }
}
