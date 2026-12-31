// FUNC 801206f0 284 X003
// MATCHING 801206f0 284
#include "spad.h"
#include "TOBJ.H"
extern short COLLISION_HIT_HEIGHT;
extern unsigned short COLLISION_HIT_FLAGS;
extern short FUN_80040278(TObj *, int, int); /* TileCollideAt */

/* Checks if the Koma pig has reached the ground, and turns it to the slope. */
int komaPigCheckLanded(TObj *o)
{
    short v;

    if (o->b69 == 1) {
        o->d8c = 0;
        o->wb2 = 0;
        o->b69 = 0;
        o->wae = -1;
        o->b9c = 0;
        return 1;
    }
    if (FUN_80040278(o, o->h->p.whole, (short)(o->y.p.whole + 0x10)) == 0)
        return 0;
    o->b69 = 0;
    v = COLLISION_HIT_HEIGHT;
    if (v < 0)
        v = -v;
    if (v > 8)
        v = 8;
    if (COLLISION_HIT_HEIGHT < 0)
        v = -v;
    o->wb2 = v;
    o->d8c = -v & 0xff;
    o->wb6 = (-v << 2) & 0xff;
    o->wae = (*(unsigned short*)&SPAD.s284);
    o->b9c = 0;
    if ((short)((COLLISION_HIT_FLAGS >> 5) & 0xf) >= 0xe)
        o->w98 = 0;
    return 1;
}
