// VERSION SLPM_80165 x00 800FDEEC 288
// FLAGS -O2 -G0
#if defined(VERSION_SLPM_80165)
// Demo version of func_80104AA4_slps01144 (src/playerBittenCarryAirStep.c) with setFacingFromPad inline (d-pad
// bits shifted left by 8).
#include "TOBJ.H"
extern TObj *BITTEN_OBJECT;
extern volatile unsigned short PAD_PRESSED;

/* Turns the player with the left and right buttons. */
static __inline__ void demoSetFacingFromPad(void *o)
{
    unsigned short v = *(unsigned short *)((char *)o + 0x2e) & 1;
    volatile unsigned short *p = &PAD_PRESSED;
    *(unsigned short *)((char *)o + 0x2e) = v;
    if (*p & 0x2000) {
        *(short *)((char *)o + 0x2e) = 0;
    } else {
        *(unsigned short *)((char *)o + 0x2e) = (*p & 0x8000) ? 1 : (v | 2);
    }
}
extern void FUN_8010f0f4(TObj *);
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
    demoSetFacingFromPad(o);
    FUN_8010f0f4(o);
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
#endif
