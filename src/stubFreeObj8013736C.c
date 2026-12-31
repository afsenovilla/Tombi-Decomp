// FUNC 8013736c 12 X000
// MATCHING 8013736c 12
// probably: step stub: b04 = 3 (free)
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj8013736C(TObj *o)
{
    o->b04 = 3;
}
