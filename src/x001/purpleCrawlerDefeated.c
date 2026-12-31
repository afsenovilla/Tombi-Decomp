// FUNC 8012b184 336 X001
// MATCHING 8012b184 336
#include "TOBJ.H"
extern char MOVE_TABLE_2[];
extern void *D_8013FC94[];
extern void FUN_8001fe6c(TObj *); /* AnimLoadDuration */
extern void applyFrameVelocityX(TObj *);
extern void applyAnimVelocityX(TObj *, unsigned short);

/* The defeated purple crawler flies off the screen. */
void purpleCrawlerDefeated(TObj *o)
{
    switch (o->state) {
    case 0:
        o->active = 2;
        o->b0b = 1;
        o->b0f = 4;
        o->velV = -0x400;
        o->movetab = MOVE_TABLE_2;
        o->wac = 9;
        o->animFrame &= 1;
        o->state++;
        o->anim = D_8013FC94[0];
        FUN_8001fe6c(o);
        break;
    case 1:
        if (o->w98 == 0) applyFrameVelocityX(o);
        else applyAnimVelocityX(o, 1 - o->animFrame);
        o->velV += 0x40;
        if (o->velV > 0x400) o->velV = 0x400;
        o->y.raw += o->velV << 8;
        break;
    }
    if (o->animFrame & 1) o->d8c = (o->d8c + 0x14) & 0xff;
    else o->d8c = (o->d8c - 0x14) & 0xff;
}
