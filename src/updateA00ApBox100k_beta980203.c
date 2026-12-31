// VERSION BETA_980203 x00 8012598C 592
#if defined(VERSION_BETA_980203)
// Beta version: PAL updateA00ApBox100k.c with a bigger hit box (0x12, 0x24, 0x24, 0x24).
#include "TOBJ.H"
#include "raw7.h"
extern char A00_AP_BOX_100K_ITEM_ENTRY[];
extern void ObjCullRegister(TObj *);
extern void a00ApBox100kShowRequiredAp(TObj *);
extern void a00ApBox100kCheckAp(TObj *);
extern void a00ApBox100kOpenAnim(TObj *);
extern void ObjFreeDup(TObj *);
extern void spawnItemFromEntry(void *, Fix16 *, int, int, TObj *);

/* Handler of the 100,000 AP box of area 0: shows the points needed, opens and gives its prize. */
void updateA00ApBox100k(TObj *o)
{
    Fix16 v[3];

    switch (o->b04) {
    case 0:
        o->b04++;
        o->d88 = 0xc00;
        o->b0a = 0x13;
        o->w74 = 0xc00;
        o->w76 = 0xc00;
        o->w78 = 0xc00;
        o->d84 = 0;
        o->d8c = 0;
        o->b69 = 0;
        o->timer = 0x20;
        if (o->b0c == 0) {
            o->box0 = 0x12;
            o->box1 = 0x24;
            o->box2 = 0x24;
            o->box3 = 0x24;
        } else {
            o->active = 2;
        }
        break;
    case 1:
        ObjCullRegister(o);
        if (o->b0c == 0) {
            a00ApBox100kShowRequiredAp(o);
            a00ApBox100kCheckAp(o);
            o->b69 = 0;
        } else {
            o->b04 = ((TObj *)o->d90)->b04;
            o->step = ((TObj *)o->d90)->step;
            o->state = ((TObj *)o->d90)->state;
        }
        break;
    case 2:
        ObjCullRegister(o);
        switch (o->step) {
        case 0:
            if (o->b0c == 0) {
                v[0].p.whole = o->h->p.whole;
                v[1].p.whole = o->y.p.whole - 0x20;
                v[2].p.whole = o->d->p.whole;
                spawnItemFromEntry(A00_AP_BOX_100K_ITEM_ENTRY, v, 0, -0x400, o);
                U8((*(void **)&o->wb4), 4) = 2;
                U8((*(void **)&o->wb8), 4) = 2;
                U8((*(void **)&o->wbc), 4) = 2;
                U8(PTR(o, 0xc0), 4) = 2;
                U8(PTR(o, 0xc4), 4) = 2;
                U8(PTR(o, 0xc8), 4) = 2;
            }
            o->step++;
            break;
        case 1:
            a00ApBox100kOpenAnim(o);
            break;
        case 2:
            o->b04 = 3;
            break;
        }
        break;
    case 3:
        ObjFreeDup(o);
        break;
    }
}
#endif
