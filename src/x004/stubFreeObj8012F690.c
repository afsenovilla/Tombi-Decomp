// FUNC 8012f690 12 X004
// MATCHING 8012f690 12
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj8012F690(TObj *o)
{
    o->b04 = 3;
}
