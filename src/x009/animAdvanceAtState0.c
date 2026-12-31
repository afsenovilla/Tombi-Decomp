// FUNC 8012452c 48 X009
// MATCHING 8012452c 48
#include "TOBJ.H"
extern void AnimAdvance(TObj *);

/* Advances the animation while the object is in its first state. */
void animAdvanceAtState0(TObj *o)
{
    if (o->state == 0) AnimAdvance(o);
}
