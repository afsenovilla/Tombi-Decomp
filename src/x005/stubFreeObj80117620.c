// FUNC 80117620 12 X005
// MATCHING 80117620 12
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj80117620(TObj *o)
{
    o->b04 = 3;
}
