// FUNC 800fc044 12 I0NFO2
// MATCHING 800fc044 12
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj800FC044(TObj *o)
{
    o->b04 = 3;
}
