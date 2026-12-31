// FUNC 80117184 12 X016
// MATCHING 80117184 12
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj80117184(TObj *o)
{
    o->b04 = 3;
}
