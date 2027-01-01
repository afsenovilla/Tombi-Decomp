// FUNC 801128f0 8 X005
// MATCHING 801128f0 8
#include "TOBJ.H"

/* Sets the draw layer of the object (+0xA) to 0. Nothing calls it. */
void clearObjectB0A(TObj *o)
{
    o->b0a = 0;
}
