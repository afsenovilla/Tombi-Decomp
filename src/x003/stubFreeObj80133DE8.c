// FUNC 80133de8 12 X003
// MATCHING 80133de8 12
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj80133DE8(TObj *o)
{
    o->b04 = 3;
}
