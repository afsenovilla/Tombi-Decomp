// FUNC 80119b9c 12 X011
// MATCHING 80119b9c 12
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj80119B9C(TObj *o)
{
    o->b04 = 3;
}
