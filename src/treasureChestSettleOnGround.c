// FUNC 80112918 184 X000
// MATCHING 80112918 184
// VERSION SLPM_80165 x00 8010CE18 164
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x000 80112918 (treasureChestSettleOnGround.c): does not store the position at +0x30/+0x34.
#include "TOBJ.H"
extern short COLLISION_HIT_HEIGHT;
extern short TileCollideAt(TObj *, int, int);
extern void ObjCullRegister(TObj *);

/* Treasure chest: rests on the ground, tilted by the slope. */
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
    case 1:
        ObjCullRegister(o);
    }
}
#else
#include "TOBJ.H"
extern short COLLISION_HIT_HEIGHT;
extern short TileCollideAt(TObj *, int, int);
extern void ObjCullRegister(TObj *);

/* Treasure chest: rests on the ground, tilted by the slope. */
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
#endif
