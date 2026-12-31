// FUNC 800eeac8 288 I0NFO2
// MATCHING 800eeac8 288
#include "TOBJ.H"
#include "spad.h"
extern void freeObjectLayer2(TObj *o);
extern void AnimLoadDuration(TObj *o);
extern void ObjCullRegister(TObj *o);
extern void topdownTalkSpotStep(TObj *o);
extern void *D_8001219C[];
extern short D_800FED58[][4];

/* Handler of an invisible spot that can be read or talked to. */
void topdownTalkSpotHandler(TObj *o)
{
    switch (o->b04) {
    case 0: {
        int t;
        o->w1e = 0x15;
        t = SPAD.i2d8;
        o->box0 = 4;
        o->box1 = 8;
        o->box2 = 8;
        o->box3 = 0x20;
        o->b0d = 0;
        *(signed char *)&o->b0f = -0xB;
        o->d3c = t;
        o->anim = D_8001219C[D_800FED58[o->subtype][0]];
        AnimLoadDuration(o);
        o->b68 = 0;
        o->b69 = 0;
        o->b04 = 1;
        o->step = 0;
        o->state = 0;
        break;
    }
    case 1:
        ObjCullRegister(o);
        topdownTalkSpotStep(o);
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
