// FUNC 800ef460 48 X006
// MATCHING 800ef460 48
#include "TOBJ.H"

/* Adds the object's speed to its depth and vertical position. */
void objApplyDepthVelocity(TObj *o)
{
    o->d->raw += o->velH << 8;
    o->y.raw += o->velV << 8;
}
