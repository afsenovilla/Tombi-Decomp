// FUNC 8012d5cc 12 X010
// MATCHING 8012d5cc 12
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj8012D5CC(TObj *o)
{
    o->b04 = 3;
}
