// FUNC 8012f3b0 372 X003
// MATCHING 8012f3b0 372
#include "TOBJ.H"
extern void applyAnimVelocityX(TObj *, unsigned short);
extern void AnimLoadDuration(TObj *);
extern char MOVE_TABLE_2[];
extern void *WINGED_FORK_PIG_ANIMS[];

/* The defeated winged pig falls off the screen. */
void wingedForkPigDefeated(TObj *o)
{
    int x;

    switch (o->state) {
    case 0:
        o->active = 2;
        o->b0b = 1;
        o->b0f = 4;
        o->d8c = 0;
        o->animFrame = o->w7a & 1;
        if (o->step == 0) o->velV = 0;
        else o->velV = -0x400;
        o->movetab = MOVE_TABLE_2;
        o->state++;
        if (o->subtype == 0) o->wac = 0x1c;
        else o->wac = 0xb;
        o->anim = WINGED_FORK_PIG_ANIMS[o->wac];
        AnimLoadDuration(o);
        break;
    case 1:
        if (o->step == 2) applyAnimVelocityX(o, 1 - o->animFrame);
        o->velV += 0x20;
        if (o->velV > 0x400) o->velV = 0x400;
        o->y.raw += o->velV << 8;
        break;
    }
    if (o->animFrame & 1) x = o->d8c + 20;
    else x = o->d8c - 20;
    o->d8c = x & 0xff;
}
