// FUNC 80049cdc 1096 MAIN0
// MATCHING 80049cdc 1096
// VERSION SLPS_01144 slps01144 80054D8C 1096
#if defined(VERSION_SLPS_01144)
#include "spad.h"
#include "gcd.h"
#include "gvars.h"
#include "TOBJ.H"
#include "gamestate.h"
#include "gametask.h"
typedef struct { char p[0x4c]; short w4c; short w4e; } G4;
extern TObj PLAYER;
extern int AnimAdvance(TObj *);
extern void playerSetAnim(TObj *, int, int);
extern void AnimLoadDuration(TObj *);

/* Event object that takes control of the player in a scene and plays their animations on a timer. */
void func_80054D8C(TObj *o)
{
    TObj *pl = &PLAYER;
    switch (o->state) {
    case 0:
        if ((*(int *)&pl->b04 & 0xffffff) == 0x23001) {
            pl->active = 5;
            pl->visible = 1;
            pl->b04 = 5;
            pl->step = 0;
            pl->state = 0;
            o->timer = 50;
            o->state++;
        }
        break;
    case 1:
        AnimAdvance(o);
        if (o->timer == 0) {
            if (pl->state == 2) {
                o->timer = 16;
                o->state++;
                pl->visible = 1;
                pl->b04 = 5;
                pl->step = 0x41;
                pl->state = 0;
                playerSetAnim(pl, 0, 0);
            }
        } else {
            o->timer--;
        }
        break;
    case 2:
        o->h->p.whole++;
        if ((*(short*)((char*)&SPAD.i174 + 2)) + 0x136 < o->h->p.whole)
            o->h->p.whole = (*(short*)((char*)&SPAD.i174 + 2)) + 0x136;
        AnimAdvance(o);
        if (--o->timer == -1) {
            o->timer = 40;
            o->state++;
            o->wac = 0;
            o->anim = (*(void ***)&o->wa8)[0];
            AnimLoadDuration(o);
            o->b0f = pl->b0f - 2;
        }
        break;
    case 3:
        if (--o->timer == -1)
            o->state++;
        break;
    case 4:
        pl->animFrame = 0;
        playerSetAnim(pl, 1, 0);
        o->state++;
        break;
    case 5:
        AnimAdvance(pl);
        pl->h->p.whole++;
        if (pl->h->p.whole >= o->h->p.whole) {
            pl->h->p.whole = o->h->p.whole;
            o->timer = 30;
            o->state++;
            playerSetAnim(pl, 0x2c, 0);
        }
        break;
    case 6:
        if (--o->timer == -1)
            o->state++;
        pl->y.raw -= 0x8000;
        break;
    case 7:
        o->wac = 1;
        o->anim = (*(void ***)&o->wa8)[1];
        AnimLoadDuration(o);
        o->timer = 70;
        o->velV = 0;
        o->state++;
        break;
    case 8:
        if (--o->timer == -1) {
            o->state++;
            GVARS.fadeEffect = 0;
            GAME.fadeScreenControl = 3;
        }
        o->velV += 0x20;
        if (o->velV > 0x600)
            o->velV = 0x600;
        o->y.raw -= o->velV << 8;
        pl->y.raw -= o->velV << 8;
        break;
    case 9:
        o->velV += 0x20;
        if (o->velV > 0x600)
            o->velV = 0x600;
        o->y.raw -= o->velV << 8;
        pl->y.raw -= o->velV << 8;
        if (GAME.fadeScreenControl == 1) {
            GCD.bcff9 = 1;
            if ((*(int*)&GAME.selectedArea) == 0x7000E && GAME.purifiedAreas == 0xff) {
                o->state++;
            } else {
                TASK_C->mode = 7;
                TASK_C->step = 0;
            }
        }
        break;
    case 10:
        break;
    }
}
#else
#include "spad.h"
#include "gcd.h"
#include "gvars.h"
#include "TOBJ.H"
#include "gamestate.h"
#include "gametask.h"
typedef struct { char p[0x4c]; short w4c; short w4e; } G4;
extern TObj PLAYER;
extern int AnimAdvance(TObj *);
extern void playerSetAnim(TObj *, int, int);
extern void AnimLoadDuration(TObj *);

/* Event object that takes control of the player in a scene and plays their animations on a timer. */
void eventTakePlayerControlA(TObj *o)
{
    TObj *pl = &PLAYER;
    switch (o->state) {
    case 0:
        if ((*(int *)&pl->b04 & 0xffffff) == 0x23001) {
            pl->active = 5;
            pl->visible = 1;
            pl->b04 = 5;
            pl->step = 0x41;
            pl->state = 0;
            o->timer = 50;
            o->state++;
        }
        break;
    case 1:
        AnimAdvance(o);
        if (o->timer == 0) {
            o->timer = 16;
            o->state++;
            pl->visible = 1;
            pl->b04 = 5;
            pl->step = 0x41;
            pl->state = 0;
            pl->d8c = 0;
            pl->animFrame = 0;
            playerSetAnim(pl, 0, 0);
        } else {
            o->timer--;
        }
        break;
    case 2:
        o->h->p.whole++;
        if ((*(short*)((char*)&SPAD.i174 + 2)) + 0x134 < o->h->p.whole)
            o->h->p.whole = (*(short*)((char*)&SPAD.i174 + 2)) + 0x134;
        AnimAdvance(o);
        if (--o->timer == -1) {
            o->timer = 40;
            o->state++;
            o->wac = 0;
            o->anim = (*(void ***)&o->wa8)[0];
            AnimLoadDuration(o);
            o->b0f = pl->b0f - 2;
        }
        break;
    case 3:
        if (--o->timer == -1)
            o->state++;
        break;
    case 4:
        pl->animFrame = 0;
        playerSetAnim(pl, 1, 0);
        o->state++;
        break;
    case 5:
        AnimAdvance(pl);
        pl->h->p.whole++;
        if (pl->h->p.whole >= o->h->p.whole) {
            pl->h->p.whole = o->h->p.whole;
            o->timer = 30;
            o->state++;
            playerSetAnim(pl, 0x2c, 0);
        }
        break;
    case 6:
        if (--o->timer == -1)
            o->state++;
        pl->y.raw -= 0x8000;
        break;
    case 7:
        o->wac = 1;
        o->anim = (*(void ***)&o->wa8)[1];
        AnimLoadDuration(o);
        o->timer = 70;
        o->velV = 0;
        o->state++;
        break;
    case 8:
        if (--o->timer == -1) {
            o->state++;
            GVARS.fadeEffect = 0;
            GAME.fadeScreenControl = 3;
        }
        o->velV += 0x20;
        if (o->velV > 0x600)
            o->velV = 0x600;
        o->y.raw -= o->velV << 8;
        pl->y.raw -= o->velV << 8;
        break;
    case 9:
        o->velV += 0x20;
        if (o->velV > 0x600)
            o->velV = 0x600;
        o->y.raw -= o->velV << 8;
        pl->y.raw -= o->velV << 8;
        if (GAME.fadeScreenControl == 1) {
            GCD.bcff9 = 1;
            if ((*(int*)&GAME.selectedArea) == 0x7000E && GAME.purifiedAreas == 0xff) {
                o->state++;
            } else {
                TASK_C->mode = 7;
                TASK_C->step = 0;
            }
        }
        break;
    case 10:
        break;
    }
}
#endif
