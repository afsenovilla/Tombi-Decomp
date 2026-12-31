// FUNC 80127d54 368 X004
// MATCHING 80127d54 368
#include "TOBJ.H"

extern void *D_80134D84;
void AnimLoadDuration(TObj *o);
int AnimAdvance(TObj *o);

/* The flying animal goes away after carrying the player. */
void homingCarrierFlyerReturn(TObj *o)
{
    switch (o->state) {
    case 0:
        o->state++;
        o->velV = 0x600;
        o->velH = -0x200;
        o->velX = 0x10;
        o->anim = D_80134D84;
        AnimLoadDuration(o);
        break;
    case 1:
        o->y.raw += o->velV << 8;
        o->h->raw += o->velH << 8;
        o->velH += o->velX;
        if (o->velH == 0) {
            o->animFrame = 1;
            o->state++;
        }
        break;
    case 2:
        AnimAdvance(o);
        if (o->y.p.whole < -0x3c) {
            o->y.raw += o->velV << 8;
        } else {
            o->d88 = 0;
            o->state++;
        }
        break;
    case 3:
        o->h->p.whole = o->d30;
        o->y.p.whole = o->d34;
        o->d->p.whole = o->d38;
        o->step = 0;
        o->state = 0;
        break;
    }
}
