// FUNC 80126f64 128 X001
// MATCHING 80126f64 128
#include "spad.h"
#include "TOBJ.H"

extern short GRAB_POINT_OFFSET;
extern short probeGrabPointInBoxA(TObj *, TObj *);

/* Checks if the player can grab the object that blocks the flower tower. */
void flowerTowerBlockerGrabProbe(TObj *o, TObj *e)
{
    if (e->subtype && probeGrabPointInBoxA(o, e)) {
        o->b9e = 4;
        o->wba = 0;
        o->velY = 0;
        SPAD.s19e = 0;
        o->wb8 = GRAB_POINT_OFFSET;
        e->b68 = 1;
        (*(TObj **)&SPAD.p3c0) = e;
    }
}
