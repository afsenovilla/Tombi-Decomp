// FUNC 801369f8 180 X001
// MATCHING 801369f8 180
#include "spad.h"
#include "gcd.h"
#include "TOBJ.H"
extern void *D_8013E570[];
extern void AnimLoadDuration(TObj *);

/* Sets up the character who tells about the puppies, only during that event. */
void initPuppyRumorNpc(TObj *o)
{
    unsigned char k = GCD.bceab;

    if (k != 0 && k < 3) {
        o->box0 = 8;
        o->box1 = 0x10;
        o->box2 = 0x18;
        o->box3 = 0x20;
        o->d8c = 0;
        o->w1e = 10;
        o->b0d = 0;
        o->category |= 0x80;
        o->d3c = ((int*)&SPAD.i2d4)[0];
        o->anim = D_8013E570[0];
        o->b0a = 2;
        AnimLoadDuration(o);
        *(signed char *)&o->b0f = -10;
        o->b04 = 1;
    } else {
        o->b04 = 3;
    }
}
