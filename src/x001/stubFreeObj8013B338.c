// FUNC 8013b338 12 X001
// MATCHING 8013b338 12
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj8013B338(TObj *o)
{
    o->b04 = 3;
}
