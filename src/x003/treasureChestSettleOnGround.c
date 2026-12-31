// FUNC 80112918 184 X003
// MATCHING 80112918 184
#include "TOBJ.H"
extern short COLLISION_HIT_HEIGHT;
extern short TileCollideAt(TObj *, int, int);
extern void ObjCullRegister(TObj *);

/* Puts the treasure chest on the ground, following the slope. */
void treasureChestSettleOnGround(TObj *o)
{
    short yy;
    switch (o->step) {
    case 0:
        yy = o->y.p.whole;
        o->y.p.whole = yy + 4;
        if (TileCollideAt(o, o->h->p.whole, (short)(yy + 0x14))) {
            o->d8c = (-COLLISION_HIT_HEIGHT << 2) & 0xff;
            o->step++;
        }
        o->d30 = o->h->p.whole;
        o->d34 = o->y.p.whole;
    case 1:
        ObjCullRegister(o);
    }
}
