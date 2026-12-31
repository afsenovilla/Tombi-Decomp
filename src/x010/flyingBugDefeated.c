// FUNC 80124f0c 308 X010
// MATCHING 80124f0c 308
#include "TOBJ.H"
extern char MOVE_TABLE_2[];
extern void AnimLoadDuration(TObj *);
extern void applyAnimVelocityX(TObj *, unsigned short);
#define DA8(o) (*(void ***)((char *)(o) + 0xa8))

/* The defeated flying bug flies off the screen. */
void flyingBugDefeated(TObj *o)
{
    switch (o->state) {
    case 0:
        o->active = 2;
        o->b0b = 1;
        o->b0f = 4;
        o->velV = -0x400;
        o->movetab = MOVE_TABLE_2;
        o->wac = 4;
        o->d8c = 0;
        o->animFrame &= 1;
        o->state++;
        o->anim = DA8(o)[4];
        AnimLoadDuration(o);
        break;
    case 1:
        applyAnimVelocityX(o, 1 - o->animFrame);
        o->velV += 0x40;
        if (o->velV > 0x400) o->velV = 0x400;
        o->y.raw += o->velV << 8;
        break;
    }
    if (o->animFrame & 1) o->d8c = (o->d8c + 0x14) & 0xff;
    else o->d8c = (o->d8c - 0x14) & 0xff;
}
