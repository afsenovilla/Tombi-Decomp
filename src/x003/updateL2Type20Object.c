// FUNC 801251c4 168 X003
// MATCHING 801251c4 168
#include "spad.h"
#include "TOBJ.H"
extern void AnimLoadDuration(TObj *);
extern int ObjCullRegister(TObj *);
extern void freeObjectLayer2(TObj *);

/* Handler of layer 2 type 0x20: an object that only stays in its place. No room places it and no code that
 * creates it has been found, so what it is is not known. */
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
        ObjCullRegister(o);
        break;
    case 2:
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
