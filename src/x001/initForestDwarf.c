// FUNC 801356c0 400 X001
// MATCHING 801356c0 400
#include "spad.h"
#include "gv2.h"
#include "TOBJ.H"
#include "gamestate.h"

extern int D_8009C960A[]; /* second name for ((unsigned short*)&GAME.selectedArea) (int read; debt) */
extern void *D_8013DE38, *D_8013DE34, *D_8013DE08;
extern void *D_8013DDDC, *D_8013DDD8, *D_8013DD50;
extern void FUN_8001fe6c(TObj *); /* AnimLoadDuration */

/* Sets up a forest dwarf: box, graphics and animation by the area. */
void initForestDwarf(TObj *o)
{
    TObj *p;

    o->box0 = 8;
    o->box1 = 0x10;
    o->box2 = 8;
    o->box3 = 0x10;
    if (D_8009C960A[0] == 0x20001) o->w1e = 2;
    else o->w1e = 1;
    if (((unsigned short*)&GAME.selectedArea)[0] == 1 && GAME.selectedSection < 2) {
        o->d3c = SPAD.i2d0;
        switch (o->subtype) {
        case 2:
            o->anim = D_8013DE38;
            break;
        case 3:
            o->anim = D_8013DE34;
            break;
        default:
            o->anim = D_8013DE08;
            break;
        }
    } else {
        o->d3c = SPAD.i2e4;
        switch (o->subtype) {
        case 2:
            o->anim = D_8013DDDC;
            break;
        case 3:
            o->anim = D_8013DDD8;
            break;
        default:
            o->anim = D_8013DD50;
            break;
        }
    }
    o->b0d = 0;
    o->category |= 0x80;
    FUN_8001fe6c(o);
    o->b04++;
    if ((GV2.sc0 >> (o->b0c - 1)) & 1) {
        p = (TObj *)o->d94;
        o->b04 = 3;
        p->b04 = 3;
    }
}
