// FUNC 80119740 12 X017
// MATCHING 80119740 12
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj80119740(TObj *o)
{
    o->b04 = 3;
}
