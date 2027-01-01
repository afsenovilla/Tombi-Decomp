// FUNC 80131904 196 X001
// MATCHING 80131904 196
#include "spad.h"
#include "TOBJ.H"

extern void *D_8013E690;
extern void AnimLoadDuration(TObj *);
extern int ObjCullRegister(TObj *);
extern void freeObjectLayer2(TObj *);

/* Handler of the rope wound round its stake at the end of the rope bridge (room 1:0). It only stays in its
 * place. */
void updateRopeStake(TObj *o)
{
    switch (o->b04) {
    case 0:
        o->box0 = 8;
        o->b0d = 0;
        o->box1 = 0x10;
        o->box3 = 0xc;
        o->box2 = 0;
        o->w1e = 8;
        o->anim = D_8013E690;
        o->d3c = ((int*)&SPAD.i2d4)[0];
        o->b04++;
        AnimLoadDuration(o);
        break;
    case 1:
        ObjCullRegister(o);
        break;
    case 2:
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
