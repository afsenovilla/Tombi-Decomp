// FUNC 800eb9f0 344 X013
// MATCHING 800eb9f0 344
#include "TOBJ.H"
extern void ObjCullRegister(TObj *o);
extern void AnimLoadDuration(TObj *o);
extern void ObjFree(TObj *o);
extern void *TBL_80012150[];
extern int D_1f8002d8[];
extern unsigned short TICK_COUNT;

/* Handler of a floating digit. */
void updateDigitSprite(TObj *o)
{
    switch (o->b04) {
    case 0:
        o->b04++;
        o->w1e = 0x14;
        *(signed char *)&o->b0f = -0x14;
        o->animFrame = 1;
        o->b0d = 0;
        o->d3c = D_1f8002d8[0];
        o->anim = TBL_80012150[o->b0c];
        AnimLoadDuration(o);
        break;
    case 1:
        ObjCullRegister(o);
        break;
    case 2:
        switch (o->step) {
        case 0:
            o->timer = 0x1e;
            o->step++;
            break;
        case 1:
            if ((TICK_COUNT >> 2) & 1)
                ObjCullRegister(o);
            if (--o->timer == -1)
                o->b04 = 3;
            break;
        }
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
