// FUNC 80104dc8 216 X006
// MATCHING 80104dc8 216
#include "TOBJ.H"
extern TObj *BITTEN_OBJECT;
extern void setFacingFromPad(TObj *);
extern void FUN_8010f0f4(TObj *); /* ObjGravityStep */
extern void FUN_8001fd94(TObj *); /* ObjAddVelY7E */
extern void FUN_8001fec0(TObj *); /* AnimAdvance */
extern void FUN_80040278(TObj *, int, int); /* TileCollideAt */
extern int FUN_8003facc(TObj *); /* ObjCheckHeadCollision */

/* Moves the player and the object they hold through the air. No caller found. */
void playerBittenCarryAirStep(TObj *o)
{
    TObj *p = BITTEN_OBJECT;

    p->h->p.whole = o->h->p.whole;
    p->y.p.whole = o->y.p.whole + p->box2;
    setFacingFromPad(o);
    FUN_8010f0f4(o);
    FUN_8001fd94(o);
    FUN_8001fec0(o);
    if (o->velY > 0) {
        o->b9c = 2;
        o->d84 = 0;
        o->velY = 0;
        o->substep = 1;
    }
    FUN_80040278(o, o->h->p.whole, (short)(o->y.p.whole + 0x10));
    if (FUN_8003facc(o) != 0) {
        o->b9c = 2;
        o->d84 = 0;
        o->velY = 0;
        o->substep = 1;
    }
}
