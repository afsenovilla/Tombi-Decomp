// FUNC 80137f48 12 X000
// MATCHING 80137f48 12
// probably: step stub: b04 = 3 (free)
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj80137F48(TObj *o)
{
    o->b04 = 3;
}
