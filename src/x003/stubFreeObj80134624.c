// FUNC 80134624 12 X003
// MATCHING 80134624 12
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj80134624(TObj *o)
{
    o->b04 = 3;
}
