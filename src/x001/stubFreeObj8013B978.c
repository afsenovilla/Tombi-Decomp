// FUNC 8013b978 12 X001
// MATCHING 8013b978 12
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj8013B978(TObj *o)
{
    o->b04 = 3;
}
