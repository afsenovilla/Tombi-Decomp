// FUNC 801280c0 84 X004
// MATCHING 801280c0 84
#include "TOBJ.H"
typedef struct { void **anims; int a; int b; } AT;
extern AT MERMAID_DEFS_ANIMS[];
extern void AnimJump(TObj *, short);

/* Sets an animation of the mermaid. */
void mermaidSetAnim(TObj *o, short n, short k)
{
    o->anim = MERMAID_DEFS_ANIMS[o->subtype].anims[n];
    AnimJump(o, k);
}
