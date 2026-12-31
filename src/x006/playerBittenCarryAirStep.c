// FUNC 80104dc8 216 X006
// MATCHING 80104dc8 216
#include "TOBJ.H"
extern TObj *BITTEN_OBJECT;
extern void setFacingFromPad(TObj *);
extern void ObjGravityStep(TObj *);
extern void ObjAddVelY7E(TObj *);
extern void AnimAdvance(TObj *);
extern void TileCollideAt(TObj *, int, int);
extern int ObjCheckHeadCollision(TObj *);

/* Moves the player and the object they hold through the air. No caller found. */
void playerBittenCarryAirStep(TObj *o)
{
    TObj *p = BITTEN_OBJECT;

    p->h->p.whole = o->h->p.whole;
    p->y.p.whole = o->y.p.whole + p->box2;
    setFacingFromPad(o);
    ObjGravityStep(o);
    ObjAddVelY7E(o);
    AnimAdvance(o);
    if (o->velY > 0) {
        o->b9c = 2;
        o->d84 = 0;
        o->velY = 0;
        o->substep = 1;
    }
    TileCollideAt(o, o->h->p.whole, (short)(o->y.p.whole + 0x10));
    if (ObjCheckHeadCollision(o) != 0) {
        o->b9c = 2;
        o->d84 = 0;
        o->velY = 0;
        o->substep = 1;
    }
}
