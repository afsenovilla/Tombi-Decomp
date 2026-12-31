// FUNC 801137bc 204 X000
// MATCHING 801137bc 204
// probably: player event step: sinks 4 px/frame with the floor probe for timer frames; unreferenced
#include "TOBJ.H"
extern void func_8001fec0(TObj *o); /* AnimAdvance */
extern void func_80040278(TObj *o, int a, int b); /* TileCollideAt */

/* Event step of the player: sinks into the ground for a time. No caller found. */
void playerEventSinkStep(TObj *o)
{
    switch (o->state) {
    case 0:
        o->velX = 0;
        o->velY = 0;
        o->velH = 0;
        o->velV = 0;
        o->state = o->state + 1;
    case 1:
        func_8001fec0(o);
        o->y.raw += 0x40000;
        func_80040278(o, o->h->p.whole, (short)(o->y.p.whole + o->box3 - o->box2));
        if (--o->timer == 0) {
            o->b6a = 0;
            o->step = 0;
            o->state = 0;
        }
    }
}
