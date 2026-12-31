// FUNC 801177c4 264 X014
// MATCHING 801177c4 264
#include "spad.h"
#include "TOBJ.H"
extern void *D_8012A028[];
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern void ObjListPush_1F800220(TObj *);
extern void ObjFree(TObj *);

/* Handler of an animated decoration sprite of the Evil Pigs' rooms. */
void updateBossRoomDecorSpriteB(TObj *o)
{
    unsigned char b = o->b04;

    switch (b) {
    case 0:
        o->b04 = b + 1;
        o->w1e = 0xc;
        o->velX = 0x80;
        if (o->subtype == 0) {
            o->ba5 = 0;
            o->ba6 = 0x40;
        } else {
            *(signed char *)&o->ba5 = -0x50;
            o->ba6 = 0;
        }
        o->d8c = 0;
        o->b0d = 0;
        o->d3c = ((int*)&SPAD.i2d4)[0];
        o->anim = D_8012A028[o->subtype];
        AnimLoadDuration(o);
        break;
    case 1:
        AnimAdvance(o);
        o->visible = 1;
        ObjListPush_1F800220(o);
        break;
    case 2:
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
