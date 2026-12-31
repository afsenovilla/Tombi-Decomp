// FUNC 8012538c 32 X001
// MATCHING 8012538c 32
#include "TOBJ.H"

extern void ropeChainsOverlapTest(TObj *, TObj *);

/* Collision of the player with the rope chains, on which they can stand. */
void ropeChainsPlayerCollision(TObj *o, TObj *p)
{
    p->b69 = 0;
    ropeChainsOverlapTest(o, p);
}
