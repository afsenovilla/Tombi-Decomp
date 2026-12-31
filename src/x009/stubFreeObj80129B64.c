// FUNC 80129b64 12 X009
// MATCHING 80129b64 12
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj80129B64(TObj *o)
{
    o->b04 = 3;
}
