// FUNC 8012f350 12 X004
// MATCHING 8012f350 12
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj8012F350(TObj *o)
{
    o->b04 = 3;
}
