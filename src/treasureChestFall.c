// FUNC 80112520 200 X000
// MATCHING 80112520 200
// VERSION SLPM_80165 x00 8010CAB4 200
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x000 80112520 (treasureChestFall.c): no active=1 on landing.
#include "TOBJ.H"
extern void ObjCullRegister(void);
extern short TileCollideAt(TObj *o, int a, int b);

/* Treasure chest: falls until it lands. */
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
            o->step = o->step + 1;
        }
        break;
    case 1:
        o->velV = 0x100;
        break;
    }
}
#else
#include "TOBJ.H"
extern void ObjCullRegister(void);
extern short TileCollideAt(TObj *o, int a, int b);

/* Treasure chest: falls until it lands. */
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
#endif
