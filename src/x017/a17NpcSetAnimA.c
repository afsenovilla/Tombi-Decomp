// FUNC 801171d0 84 X017
// MATCHING 801171d0 84
#include "TOBJ.H"
typedef struct { void **anims; int a; int b; } AT;
extern AT WATERFALL_HINT_NPC_DEFS_ANIMS[];
extern void AnimJump(TObj *, int);

/* Sets an animation of the characters of the waterfall hint. */
void a17NpcSetAnimA(TObj *o, unsigned short n, short t)
{
    o->anim = WATERFALL_HINT_NPC_DEFS_ANIMS[o->subtype].anims[n];
    AnimJump(o, t);
}
