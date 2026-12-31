// FUNC 800eea3c 64 X016
// MATCHING 800eea3c 64
#include "TOBJ.H"

/* Sets the player's movement angle from the slope of the floor. */
void playerSetAngleFromSlope(TObj *o)
{
    short v = o->wb0;
    if (v < 0) o->wb6 = (short)((v << 2) + 0x100) & 0xff;
    else if (v > 0) o->wb6 = (short)(v << 2) & 0xff;
    else o->wb6 = 0;
}
