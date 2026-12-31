// FUNC 801180bc 84 X017
// MATCHING 801180bc 84
#include "TOBJ.H"
typedef struct { void **anims; int a; int b; } AT;
extern AT RAFT_RETURN_NPC_DEFS_ANIMS[];
extern void AnimJump(TObj *, int);

/* Sets an animation of the characters with the raft. */
void a17NpcSetAnimB(TObj *o, unsigned short n, short t)
{
    o->anim = RAFT_RETURN_NPC_DEFS_ANIMS[o->subtype].anims[n];
    AnimJump(o, t);
}
