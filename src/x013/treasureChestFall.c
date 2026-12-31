// FUNC 80112520 200 X013
// MATCHING 80112520 200
#include "TOBJ.H"
extern void ObjCullRegister(void);
extern short TileCollideAt(TObj *o, int a, int b);

/* The treasure chest falls to the ground. */
void treasureChestFall(TObj *o)
{
    ObjCullRegister();
    switch (o->step) {
    case 0:
        o->velV = o->velV + 0x20;
        if (o->velV > 0x400) {
            o->velV = 0x400;
        }
        o->y.raw += o->velV << 8;
        if (TileCollideAt(o, o->h->p.whole, (short)(o->y.p.whole + 0x10)) != 0) {
            o->active = 1;
            o->step = o->step + 1;
        }
        break;
    case 1:
        o->velV = 0x100;
        break;
    }
}
