// FUNC 8012c220 908 X010
// MATCHING 8012c220 908
#include "gcd.h"
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"

extern void *D_801322F4[], *D_801322E4[];
extern void ObjSetFacingToPlayer(TObj *);
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern TObj *showMessageBoxDirect(int, int, void *);
extern void setEventComplete(int, int);

/* The player asks the tree where the five golden items are. */
void nobleTreeGoldenItemsAsk(TObj *o)
{
    switch (o->state) {
    case 0:
        o->state++;
        ObjSetFacingToPlayer(o);
        ((unsigned char*)&PLAYER.obj.b04)[0] = 5;
        ((unsigned char*)&GVARS.b3f)[0] = 1;
        ((unsigned char*)&GVARS.b42)[0] = 1;
        ((unsigned char*)&PLAYER.obj.step)[0] = 0;
        ((unsigned char*)&PLAYER.obj.state)[0] = 0;
        o->wac = 5;
        o->anim = D_801322F4[0];
        AnimLoadDuration(o);
        o->d90 = (int)showMessageBoxDirect(2, 0x26, &o->a);
    case 1:
        AnimAdvance(o);
        if (((TObj *)o->d90)->b04 == 2) {
            ((TObj *)o->d90)->b04 = 3;
            o->timer = 0x20;
            o->animFrame = 0;
            o->state++;
        }
        break;
    case 2:
        switch (o->substep) {
        case 0:
            AnimAdvance(o);
            o->a.p.whole++;
            o->y.raw += -0x8000;
            if (--o->timer == -1) {
                o->timer = 0x20;
                goto next;
            }
            break;
        case 1:
            AnimAdvance(o);
            if (--o->timer == -1) {
                o->timer = 0x20;
                o->wac = 5;
                o->substep++;
                o->animFrame = 1 - o->animFrame;
                o->anim = D_801322F4[0];
                AnimLoadDuration(o);
            }
            break;
        case 2:
            AnimAdvance(o);
            o->a.p.whole--;
            o->y.raw += 0xa000;
            if (--o->timer == -1) {
            next:
                o->wac = 1;
                o->substep++;
                o->anim = D_801322E4[0];
                AnimLoadDuration(o);
            }
            break;
        case 3:
            if (AnimAdvance(o)) {
                o->wac = 5;
                o->anim = D_801322F4[0];
                AnimLoadDuration(o);
                o->substep = 0;
                o->state++;
            }
            break;
        }
        break;
    case 3:
        o->state++;
        o->d90 = (int)showMessageBoxDirect(2, 0x27, &o->a);
        break;
    case 4:
        AnimAdvance(o);
        if (((TObj *)o->d90)->b04 == 2) {
            ((TObj *)o->d90)->b04 = 3;
            o->state++;
        }
        break;
    case 5:
        o->state++;
        o->d90 = (int)showMessageBoxDirect(2, 0x28, &o->a);
        break;
    case 6:
        AnimAdvance(o);
        if (((TObj *)o->d90)->b04 == 2) {
            ((TObj *)o->d90)->b04 = 3;
            ((unsigned char*)&GVARS.b3f)[0] = 0;
            ((unsigned char*)&GVARS.b42)[0] = 0;
            ((unsigned char*)&PLAYER.obj.b04)[0] = 1;
            ((unsigned char*)&PLAYER.obj.step)[0] = 0;
            ((unsigned char*)&PLAYER.obj.state)[0] = 0;
            o->state++;
            setEventComplete(0x3e, 1);
        }
        break;
    case 7:
        o->step = 0;
        o->state = 0;
        GCD.bd07a = 3;
        break;
    }
}
