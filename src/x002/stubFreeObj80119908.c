// FUNC 80119908 12 X002
// MATCHING 80119908 12
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj80119908(TObj *o)
{
    o->b04 = 3;
}
