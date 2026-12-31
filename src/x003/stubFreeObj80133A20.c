// FUNC 80133a20 12 X003
// MATCHING 80133a20 12
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj80133A20(TObj *o)
{
    o->b04 = 3;
}
