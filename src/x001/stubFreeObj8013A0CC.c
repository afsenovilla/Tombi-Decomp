// FUNC 8013a0cc 12 X001
// MATCHING 8013a0cc 12
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj8013A0CC(TObj *o)
{
    o->b04 = 3;
}
