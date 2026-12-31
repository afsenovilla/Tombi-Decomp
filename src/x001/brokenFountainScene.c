// FUNC 8013946c 772 X001
// MATCHING 8013946c 772
#include "spad.h"
#include "gcd.h"
#include "gvars.h"
#include "TOBJ.H"

extern char D_8013FAD4[];
extern char D_8013FADC[];
extern char D_8013FAE4[];
extern char D_8013FAEC[];
extern char D_8013FAF4[];
extern char D_8013FAFC[];
extern char D_8013FB04[];
extern char D_8013FB0C[];
static void *D_8013FA90[8] = {   /* FLOWER_TOWER_KEEPER_ANIMS */
    D_8013FAD4, D_8013FADC, D_8013FAE4, D_8013FAEC,
    D_8013FAF4, D_8013FAFC, D_8013FB04, D_8013FB0C,
};
extern void *D_8013FAB8[], *D_8013FABC[];
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern void setEventComplete(int, int);
extern void brokenFountainPoseA(TObj *);
extern void brokenFountainPoseB(TObj *);

/* Scene of the broken fountain: its character moves, makes gestures and the event is completed. */
void brokenFountainScene(TObj *o)
{
    switch (o->step) {
    case 0:
        if (GCD.bd081 == 1) {
            o->timer = 0;
            o->step++;
        }
        break;
    case 1:
        if (((SPAD.s1f8 + SPAD.i198) & 3) == 0) {
            short w = o->wac + 4;
            o->wac = w;
            o->anim = D_8013FA90[w];
            o->step++;
        }
        break;
    case 2:
        if (((SPAD.s1f8 + SPAD.i198) & 3) == 0) {
            if (++o->timer >= 0x10) {
                o->step++;
                switch (o->wac) {
                case 4:
                    o->wac = 10;
                    o->anim = D_8013FAB8[0];
                    AnimLoadDuration(o);
                    break;
                case 5:
                    o->wac = 11;
                    o->anim = D_8013FABC[0];
                    AnimLoadDuration(o);
                    break;
                case 6:
                    break;
                }
            } else {
                short w = o->wac - 4;
                o->wac = w;
                o->anim = D_8013FA90[w];
                o->step--;
            }
        }
        break;
    case 3:
        setEventComplete(0x1b, 0);
        o->timer = 0xb4;
        o->step++;
        break;
    case 4:
        AnimAdvance(o);
        if (--o->timer == -1) {
            o->step++;
            GCD.bd081 = 2;
        }
        break;
    case 5:
        AnimAdvance(o);
        if (GCD.bd081 >= 5) o->step++;
        break;
    case 6:
        switch (o->b0c) {
        case 0:
            o->state = 0;
            o->step++;
            break;
        case 1:
            brokenFountainPoseA(o);
            break;
        case 2:
            brokenFountainPoseB(o);
            break;
        }
        break;
    case 7:
        if (o->b0c == 2) {
            GCD.bd081 = 6;
            GVARS.useItemPending = 0;
            GVARS.b3f = 0;
            GVARS.b42 = 0;
            GVARS.b3e = 0;
        }
        o->step++;
        break;
    case 8:
        if (o->b0c) o->b04 = 3;
        else o->b6b = 1;
        break;
    }
}
