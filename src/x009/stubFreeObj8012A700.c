// FUNC 8012a700 12 X009
// MATCHING 8012a700 12
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj8012A700(TObj *o)
{
    o->b04 = 3;
}
