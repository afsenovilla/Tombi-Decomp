// FUNC 8011e594 484 X004
// MATCHING 8011e594 484
#include "spad.h"
#include "gcd.h"
#include "gvars.h"
#include "TOBJ.H"
extern unsigned char D_800B146D, D_800B1475, D_800B1471;
extern void *D_80134D84;
extern void FUN_8001fe6c(TObj *); /* AnimLoadDuration */
extern int FUN_800202b4(TObj *); /* ObjCullRegister */
extern void FUN_8001fec0(TObj *); /* AnimAdvance */
extern int rcos(int);
extern void setEventComplete(int, int);
extern void printInfoMessage(int, int);
extern void freeObjectLayer5(TObj *);

/* Sets the collision box of the object. */
static __inline__ void setbox(TObj *q, short a, short b, short c, short d)
{
    q->box0 = a;
    q->box1 = b;
    q->box2 = c;
    q->box3 = d;
}

/* Handler of the fish food after it is used: floats in the water and completes its event. */
void updateMightyFishFood(TObj *o)
{
    unsigned char *p;

    switch (o->b04) {
    case 0:
        p = &GVARS.useItemPending;
        if (*p != 0) {
            if (GVARS.useItemId != 0x7e) break;
            *p = 0;
            setbox(o, 8, 0x10, 8, 0x10);
            o->active = 1;
            o->b69 = 0;
            o->b0a = 0;
            o->w1e = 9;
            o->b0d = 1;
            o->w08 = 0x7a0e;
            o->anim = D_80134D84;
            o->d3c = ((int*)&SPAD.i2d4)[0];
            o->d30 = o->a.p.whole;
            o->w22 = 0;
            FUN_8001fe6c(o);
            o->b04++;
        } else {
            o->active = 2;
        }
        break;
    case 1:
        if (FUN_800202b4(o)) FUN_8001fec0(o);
        o->a.p.whole = o->d30 + (rcos(o->w22 & 0xfff) >> 7);
        if ((o->w22 & 0xfff) > 0x800) o->animFrame = 0;
        else o->animFrame = 1;
        o->w22 += 0x10;
        break;
    case 2:
        setEventComplete(0x77, 0);
        printInfoMessage(0x32, 2);
        GCD.bcd99 = 9;
        GCD.bcd9d = 0x3c;
        D_800B146D = 0x3c;
        D_800B1475 = 1;
        D_800B1471 = 0x1e;
        o->b04++;
        break;
    case 3:
        freeObjectLayer5(o);
        break;
    }
}
