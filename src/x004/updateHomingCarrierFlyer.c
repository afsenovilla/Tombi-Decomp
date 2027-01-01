// FUNC 80127ec4 508 X004
// MATCHING 80127ec4 508
#include "spad.h"
#include "TOBJ.H"

extern void *D_80134D84;
extern int DAT_1f8002d4[];
extern int ObjCullRegister(TObj *);
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern void homingCarrierFlyerChase(TObj *);
extern void homingCarrierFlyerReturn(TObj *);
extern void freeObjectLayer2(TObj *);

/* Handler of a flying animal that waits, flies to the player, stays on them until they are high enough, and
 * returns to its place. No room places it and no code that creates it has been found. */
void updateHomingCarrierFlyer(TObj *o)
{
    switch (o->b04) {
    case 0:
        o->b04++;
        o->b0d = 0;
        o->animFrame = 1;
        o->w1e = 9;
        o->anim = D_80134D84;
        o->d3c = DAT_1f8002d4[0];
        o->d30 = o->h->p.whole;
        o->d34 = o->y.p.whole;
        o->d38 = o->d->p.whole;
        break;
    case 1:
        if (ObjCullRegister(o) == 0)
            break;
        switch (o->step) {
        case 0:
            switch (o->state) {
            case 0:
                o->state++;
                o->velV = -0x20;
                o->velY = 1;
                o->anim = D_80134D84;
                AnimLoadDuration(o);
            case 1:
                AnimAdvance(o);
                o->y.raw += o->velV << 8;
                o->velV += o->velY;
                if ((unsigned short)(o->velV + 0x1f) >= 0x3f)
                    o->velY *= -1;
                if ((*(short*)((char*)&SPAD.i168 + 2)) >= 0x83) {
                    o->step = 1;
                    o->state = 0;
                }
                break;
            }
            break;
        case 1:
            homingCarrierFlyerChase(o);
            break;
        case 2:
            homingCarrierFlyerReturn(o);
            break;
        }
        break;
    case 2:
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
