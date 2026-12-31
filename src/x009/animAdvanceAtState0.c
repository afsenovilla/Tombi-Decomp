// FUNC 8012452c 48 X009
// MATCHING 8012452c 48
#include "TOBJ.H"
extern void FUN_8001fec0(TObj *); /* AnimAdvance */

/* Advances the animation while the object is in its first state. */
void animAdvanceAtState0(TObj *o)
{
    if (o->state == 0) FUN_8001fec0(o);
}
