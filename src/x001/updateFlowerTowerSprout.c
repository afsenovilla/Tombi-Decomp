// FUNC 80119874 604 X001
// MATCHING 80119874 604
#include "spad.h"
#include "gcd.h"
#include "gvars.h"
#include "TOBJ.H"
#include "gamestate.h"
extern void *D_8013E548;
extern char LAB_8001d6a4[];
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern int FUN_800202b4(TObj *); /* ObjCullRegister */
extern int spawnFlowerTowerSproutSparkle(TObj *);
extern void MusicStopOrFadeIn(int);
extern void ThreadCreate(int, void *);
extern void startAreaBgm(void);
extern void setEventStarted(int, int, int);
extern void ObjFree(TObj *);

/* Handler of the sprout of the flower tower, which grows with sparkles and music when the tear reaches it. */
void updateFlowerTowerSprout(TObj *o)
{
    switch (o->b04) {
    case 0:
    {
        int d;
        void *a;
        o->b04++;
        *(short *)((char *)o + 0x1e) = 7;
        o->b0d = 0;
        d = SPAD.i2d4;
        a = D_8013E548;
        *(signed char *)&o->b0f = -12;
        o->d3c = d;
        o->anim = a;
        AnimLoadDuration(o);
    }
        break;
    case 1:
        switch (o->step) {
        case 0:
            if (GCD.bd081 == 2)
                o->step++;
            break;
        case 1:
            if (AnimAdvance(o)) {
                o->timer = 0;
                o->step++;
            }
            FUN_800202b4(o);
            break;
        case 2:
            if (spawnFlowerTowerSproutSparkle(o)) {
                GCD.bd081 = 3;
                o->step++;
            }
            FUN_800202b4(o);
            break;
        case 3:
            FUN_800202b4(o);
            o->step++;
            GVARS.b3f = 1;
            GAME.fadeScreenControl = 3;
            break;
        case 4:
            if (GAME.fadeScreenControl == 1) {
                SPAD.b1cc = 1;
                SPAD.b1cd = 9;
                SPAD.s1c6 = 2;
                MusicStopOrFadeIn(0);
                ThreadCreate(1, LAB_8001d6a4);
                o->step++;
            }
            break;
        case 5:
            GCD.bd081 = 4;
            GAME.fadeScreenControl = 4;
            startAreaBgm();
            o->step++;
            break;
        case 6:
            setEventStarted(0xa4, 0, 0);
            o->timer = 0x1e0;
            o->step++;
            break;
        case 7:
            if (--o->timer == -1)
                o->b04 = 3;
            break;
        }
        break;
    case 2:
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
