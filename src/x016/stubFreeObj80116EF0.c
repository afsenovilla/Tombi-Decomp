// FUNC 80116ef0 12 X016
// MATCHING 80116ef0 12
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj80116EF0(TObj *o)
{
    o->b04 = 3;
}
