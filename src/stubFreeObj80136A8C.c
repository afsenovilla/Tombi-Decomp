// FUNC 80136a8c 12 X000
// MATCHING 80136a8c 12
// probably: step stub: b04 = 3 (free)
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj80136A8C(TObj *o)
{
    o->b04 = 3;
}
