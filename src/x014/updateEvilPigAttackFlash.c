// FUNC 80116ec0 476 X014
// MATCHING 80116ec0 476
#include "spad.h"
#include "TOBJ.H"
#include "gamestate.h"

extern unsigned short D_80125B70[];
extern void *D_80125C00[];
static char D_8012A1B0[72] = {
    0x31, 0, 0, 0, 0, 0, 2, 0, 0x32, 0, 0, 0, 0, 0, 3, 0,
    0x33, 0, 0, 0, 0, 0, 4, 0, 0x34, 0, 0, 0, 0, 0, 4, 0,
    0x35, 0, 0, 0, 0, 0, 4, 0, 0x36, 0, 0, 0, 0, 0, 4, 0,
    0x37, 0, 0, 0, 0, 0, 4, 0, 0x38, 0, 0, 0, 0, 0, 3, 0,
    0x39, 0, 0, 0, 0, 0, 2, -0x80,
};
extern void FUN_8001fe6c(TObj *); /* AnimLoadDuration */
extern int AnimAdvance(TObj *);
extern int ObjCullRegister(TObj *);
extern void FUN_800187e4(TObj *); /* ObjFree */

/* Handler of the flash of the Evil Pig's attack. */
void updateEvilPigAttackFlash(TObj *o)
{
    unsigned char t = o->b04;
    TObj *p;
    signed char *q;

    switch (t) {
    case 0:
        o->w1e = 1;
        o->b0d = 0x81;
        o->w08 = (D_80125B70[((unsigned short*)&GAME.selectedSection)[0]] << 6) | 0xb;
        o->animFrame = 0;
        o->anim = D_8012A1B0;
        *(void **)((char *)o + 0x94) = D_80125C00[((unsigned short*)&GAME.selectedSection)[0]];
        o->d3c = SPAD.i2dc;
        o->b04++;
        FUN_8001fe6c(o);
        o->timer = 9;
        break;
    case 1:
        switch (o->step) {
        case 0:
            if (--o->timer == -1) o->step++;
            break;
        case 1:
            p = (TObj *)o->d90;
            q = (signed char *)o->d94 + (p->wb8 & 0xe);
            o->a.p.whole = p->a.p.whole + q[0];
            o->y.p.whole = p->y.p.whole + q[1];
            if (AnimAdvance(o)) o->b04++;
            ObjCullRegister(o);
            break;
        }
        break;
    case 2:
        o->b04 = t + 1;
        break;
    case 3:
        FUN_800187e4(o);
        break;
    }
}
