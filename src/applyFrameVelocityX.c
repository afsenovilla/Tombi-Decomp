// FUNC 8001faf4 44 MAIN0
// MATCHING 8001faf4 44
#include "TOBJ.H"
/* Moves the object horizontally by the movement table entry of its current frame. */
void applyFrameVelocityX(TObj *o)
{
    o->h->raw += (*(short *)((char *)o->movetab + (o->animFrame << 2))) << 8;
}
