// FUNC 80121630 112 X009
// MATCHING 80121630 112
#include "spad.h"
#include "TOBJ.H"

extern char *getCollisionColumnPtr(short, unsigned char);
extern short testCollisionSegmentList(TObj *, short, short);

/* Gets the collision column at an X position and tests its segments against the object. */
short testCollisionSegmentsAtX(TObj *o, short x, short y, unsigned char k)
{
    (*(char **)&SPAD.p278) = getCollisionColumnPtr(x, k);
    return testCollisionSegmentList(o, x, y);
}
