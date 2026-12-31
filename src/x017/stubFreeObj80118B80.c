// FUNC 80118b80 12 X017
// MATCHING 80118b80 12
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj80118B80(TObj *o)
{
    o->b04 = 3;
}
