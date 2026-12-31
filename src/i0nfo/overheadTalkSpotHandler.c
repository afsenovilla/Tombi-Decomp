// FUNC 800ee79c 256 I0NFO
// MATCHING 800ee79c 256
#include "TOBJ.H"
#include "spad.h"
#include "raw7.h"
extern void AnimLoadDuration(TObj *o, int a);
extern void ObjCullRegister(TObj *o);
extern void overheadTalkSpotStep(TObj *o);
extern void freeObjectLayer2(TObj *o);
extern void *D_8001219C;

/* Handler of an invisible spot that can be read or talked to. */
void overheadTalkSpotHandler(TObj *o)
{
    TObj *p;
    unsigned char s = o->b04;
    switch (s) {
    case 0: {
        int t;
        o->w1e = 0x15;
        t = SPAD.i2d8;
        p = o;
        o->b0d = 0;
        o->box0 = 4;
        o->box1 = 8;
        o->box2 = 8;
        *(signed char *)&o->b0f = -0xB;
        p->box3 = 0x20;
        o->d3c = t;
        o->anim = D_8001219C;
        AnimLoadDuration(o, t);
        o->b68 = 0;
        o->b69 = 0;
        o->b04 = 1;
        o->step = 0;
        o->state = 0;
        break;
    }
    case 1:
        ObjCullRegister(o);
        overheadTalkSpotStep(o);
        break;
    case 2:
        o->b04 = s + 1;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
