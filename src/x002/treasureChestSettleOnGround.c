// FUNC 80112918 184 X002
// MATCHING 80112918 184
#include "TOBJ.H"
extern short COLLISION_HIT_HEIGHT;
extern short FUN_80040278(TObj *, int, int); /* TileCollideAt */
extern void FUN_800202b4(TObj *); /* ObjCullRegister */

/* Puts the treasure chest on the ground, following the slope. */
void treasureChestSettleOnGround(TObj *o)
{
    short yy;
    switch (o->step) {
    case 0:
        yy = o->y.p.whole;
        o->y.p.whole = yy + 4;
        if (FUN_80040278(o, o->h->p.whole, (short)(yy + 0x14))) {
            o->d8c = (-COLLISION_HIT_HEIGHT << 2) & 0xff;
            o->step++;
        }
        o->d30 = o->h->p.whole;
        o->d34 = o->y.p.whole;
    case 1:
        FUN_800202b4(o);
    }
}
