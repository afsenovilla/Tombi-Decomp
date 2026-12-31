// VERSION SLPS_01144 x10 8011C280 484
// FLAGS -O2 -G0 -fno-strength-reduce
#if defined(VERSION_SLPS_01144)
#include "spad.h"
#include "gcd.h"
#include "gvars.h"
#include "TOBJ.H"

extern void *D_8012DEB0;
extern unsigned char D_800B2F46, D_800B2F3E, D_800B2F42;
extern int ObjCullRegister(TObj *);
extern void AnimAdvance(TObj *);
extern void AnimLoadDuration(TObj *);
extern int rcos(int);
extern void func_8001C988(int, int);
extern void printInfoMessage(int, int);
extern void freeObjectLayer5(TObj *);

/* Handler of the fish food after it is used: floats in the water and completes its event. */
void func_8011C280_slps01144(TObj *o)
{
    switch (o->b04) {
    case 0:
        if (((unsigned char*)&GVARS.useItemPending)[0] != 0) {
            if (GVARS.useItemId != 0x7e) break;
            ((unsigned char*)&GVARS.useItemPending)[0] = 0;
            o->box0 = 8;
            o->box1 = 0x10;
            o->box3 = 0x10;
            o->box2 = 8;
            o->active = 1;
            o->w1e = 0xc;
            o->b69 = 0;
            o->b0a = 0;
            o->w08 = 0x7acc;
            o->b0d = 1;
            o->anim = D_8012DEB0;
            o->d3c = ((int*)&SPAD.i2d4)[0];
            o->d38 = o->b.p.whole;
            o->w22 = 0;
            AnimLoadDuration(o);
            o->b04++;
        } else {
            o->active = 2;
        }
        break;
    case 1:
        if (ObjCullRegister(o)) AnimAdvance(o);
        o->b.p.whole = o->d38 + (rcos(o->w22 & 0xfff) >> 7);
        if ((o->w22 & 0xfff) > 0x800) o->animFrame = 0;
        else o->animFrame = 1;
        o->w22 += 0x10;
        break;
    case 2:
        func_8001C988(0x77, 0);
        printInfoMessage(0x32, 2);
        GCD.bcd9a = 9;
        GCD.bcd9e = 0x3c;
        D_800B2F46 = 1;
        D_800B2F3E = 0;
        D_800B2F42 = 0x1e;
        o->b04++;
        break;
    case 3:
        freeObjectLayer5(o);
        break;
    }
}
#endif
