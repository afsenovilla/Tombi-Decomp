// VERSION SLPM_80165 x00 8012A208 540
#if defined(VERSION_SLPM_80165)
// Demo version: JP C of src/updateNpcCharles.c (func_801333FC) (1.000 masked) [-O2 -G0] (tools/demo_sweep.py)
#include "gamestate.h"
#include "TOBJ.H"
extern int DAT_1f8002d0[];
extern void *PTR_8013ac18[];
extern void *PTR_8013ac34[];
extern void *PTR_8013ac3c[];
extern unsigned char DAT_8009ce4a;
extern void AnimLoadDuration(TObj *);
extern void AnimAdvance(TObj *);
extern void ObjCullRegister(TObj *);
extern void npcCharlesHopToSpot(TObj *);
extern void npcCharlesHopAway(TObj *);
extern void freeObjectLayer2(TObj *);

/* Handler of Charles as a character of the room. */
void func_8012A208_slpm80165(TObj *o)
{
    int st;
    void *an;

    switch (o->b04) {
    case 0:
        o->box0 = 10;
        o->box1 = 0x14;
        o->box2 = 0x10;
        o->box3 = 0x20;
        o->w1e = 1;
        o->b0a = 2;
        *(signed char *)&o->b0f = -8;
        o->b0d = 0;
        o->d3c = DAT_1f8002d0[0];
        o->anim = PTR_8013ac18[0];
        AnimLoadDuration(o);
        o->d8c = 0;
        o->category |= 0x80;
        o->b04++;
        if (GAME.area00_eventControl & 0x40)
            o->b04 = 3;
        break;
    case 1:
        if (GAME.area00_eventControl & 0x40) {
            o->active = 2;
            ObjCullRegister(o);
            if (o->visible == 0)
                o->b04 = 3;
        } else {
            ObjCullRegister(o);
        }
        break;
    case 2:
        ObjCullRegister(o);
        switch (o->step) {
        case 0:
            st = o->state;
            if (st == 0) goto c0;
        chk:
            if (st == 1) goto fec;
            return;
        c0:
            an = PTR_8013ac34[0];
            goto set;
        case 1:
            st = o->state;
            if (st != 0) goto chk;
            an = PTR_8013ac3c[0];
        set:
            o->anim = an;
            AnimLoadDuration(o);
            o->state++;
            goto fec;
        case 2:
            o->b04 = 3;
            return;
        case 3:
            npcCharlesHopAway(o);
            return;
        case 4:
            break;
        default:
            return;
        }
    fec:
        AnimAdvance(o);
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
#endif
