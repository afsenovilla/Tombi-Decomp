// FUNC 801214d0 112 X009
// MATCHING 801214d0 112
#include "spad.h"
#include "TOBJ.H"

extern char *getCollisionColumnPtr(short, unsigned char);
extern short FUN_800406e8(TObj *, short, short);

/* Checks the ground under a point using the collision column of another plane. */
short columnProbeA(TObj *o, short x, short y, unsigned char k)
{
    (*(char **)&SPAD.p278) = getCollisionColumnPtr(x, k);
    return FUN_800406e8(o, x, y);
}
