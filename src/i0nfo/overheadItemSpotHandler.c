// FUNC 800ee4c0 292 I0NFO
// MATCHING 800ee4c0 292
#include "TOBJ.H"
#include "spad.h"
#include "raw7.h"
extern void AnimLoadDuration(TObj *o);
extern void overheadItemSpotUpdate(TObj *o);
extern void freeObjectLayer2(TObj *o);
extern unsigned char D_8009D064[];
extern void *OVERHEAD_ITEM_SPOT_ANIM;
extern void *OVERHEAD_ITEM_SPOT_TAKEN_ANIM;

/* Handler of the spot that needs an item. */
void overheadItemSpotHandler(TObj *o)
{
    switch (o->b04) {
    case 0: {
        int t;
        o->w1e = 0xF;
        t = SPAD.i2f8;
        S16(o, 0x6C) = 0x10;
        S16(o, 0x6E) = 0x20;
        S16(o, 0x70) = 0xD;
        o->b0d = 0;
        S16(o, 0x72) = 0x1D;
        o->b0f = 0;
        S32(o, 0x3C) = t;
        o->anim = OVERHEAD_ITEM_SPOT_ANIM;
        AnimLoadDuration(o);
        o->b04 = 1;
        o->step = D_8009D064[o->b0c];
        o->state = 0;
        break;
    }
    case 1:
        overheadItemSpotUpdate(o);
        break;
    case 2:
        if (o->state == 0) {
            o->anim = OVERHEAD_ITEM_SPOT_TAKEN_ANIM;
            AnimLoadDuration(o);
            o->state++;
        }
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
