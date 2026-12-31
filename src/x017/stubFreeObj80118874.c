// FUNC 80118874 12 X017
// MATCHING 80118874 12
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj80118874(TObj *o)
{
    o->b04 = 3;
}
