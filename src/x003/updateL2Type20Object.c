// FUNC 801251c4 168 X003
// MATCHING 801251c4 168
#include "spad.h"
#include "TOBJ.H"
extern void AnimLoadDuration(TObj *);
extern int func_800202B4(TObj *); /* ObjCullRegister */
extern void freeObjectLayer2(TObj *);

/* Handler of an object of area 3 that only stays in its place. What it is is not certain. */
void updateL2Type20Object(TObj *o)
{
    switch (o->b04) {
    case 0:
        o->b0d = 0;
        o->w1e = 8;
        o->box0 = 8;
        o->box1 = 0x10;
        o->box2 = 8;
        o->box3 = 0x10;
        o->d3c = ((int*)&SPAD.i2d4)[0];
        AnimLoadDuration(o);
        break;
    case 1:
        func_800202B4(o);
        break;
    case 2:
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
