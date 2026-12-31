// FUNC 80129900 20 X009
// MATCHING 80129900 20
#include "TOBJ.H"

/* Puts the object back in its normal state. */
void resetToB04One(TObj *o)
{
    o->b04 = 1;
    o->step = 0;
    o->state = 0;
}
