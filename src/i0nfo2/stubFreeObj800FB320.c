// FUNC 800fb320 12 I0NFO2
// MATCHING 800fb320 12
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj800FB320(TObj *o)
{
    o->b04 = 3;
}
