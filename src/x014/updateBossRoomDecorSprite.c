// FUNC 80117710 180 X014
// MATCHING 80117710 180
#include "spad.h"
#include "TOBJ.H"
extern void *D_8012A018;
extern void ObjListPush_1F800220(TObj *);
extern void ObjFree(TObj *);

/* Handler of a decoration sprite of the Evil Pigs' rooms. */
void updateBossRoomDecorSprite(TObj *o)
{
    unsigned char b = o->b04;

    switch (b) {
    case 0:
        o->b04 = b + 1;
        o->d64 = 0x6000;
        o->w1e = 0xd;
        o->b0d = 0x80;
        o->d3c = ((int*)&SPAD.i2d4)[0];
        o->anim = D_8012A018;
        break;
    case 1:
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
