// FUNC 8001fd30 24 MAIN0
// MATCHING 8001fd30 24
#include "TOBJ.H"

/* Adds the vertical velocity to the object's Y position. */
void applyObjectSpeedVertical(TObj *o)
{
    o->y.raw += o->velV << 8;
}
