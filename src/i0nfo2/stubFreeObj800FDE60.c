// FUNC 800fde60 12 I0NFO2
// MATCHING 800fde60 12
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj800FDE60(TObj *o)
{
    o->b04 = 3;
}
