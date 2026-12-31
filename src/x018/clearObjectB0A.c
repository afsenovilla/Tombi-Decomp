// FUNC 801128f0 8 X018
// MATCHING 801128f0 8
#include "TOBJ.H"

/* Clears byte +0xA of the object. Its meaning here is not certain. */
void clearObjectB0A(TObj *o)
{
    o->b0a = 0;
}
