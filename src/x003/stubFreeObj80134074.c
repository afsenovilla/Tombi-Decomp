// FUNC 80134074 12 X003
// MATCHING 80134074 12
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj80134074(TObj *o)
{
    o->b04 = 3;
}
