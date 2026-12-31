// FUNC 80117998 12 X016
// MATCHING 80117998 12
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj80117998(TObj *o)
{
    o->b04 = 3;
}
