// FUNC 8012e488 12 X010
// MATCHING 8012e488 12
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj8012E488(TObj *o)
{
    o->b04 = 3;
}
