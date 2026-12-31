// FUNC 801179a4 412 X016
// MATCHING 801179a4 412
// VERSION SLPS_01144 x16 80116D54 412
#if defined(VERSION_SLPS_01144)
// Japanese version of PAL x016 801179A4 (x016/updateBrokenStoneGearsNpc.c): 8192 -> 32, 16 -> 4096.
#include "spad.h"
#include "gcd.h"
#include "gv6.h"
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"

extern void brokenStoneGearsTalk(TObj *);
extern void brokenStoneGearsRepair(TObj *);
extern void PoolFree_1F800210(TObj *);

/* Controller of the broken stone gears. */
void updateBrokenStoneGearsNpc(TObj *o)
{
    switch (o->b04) {
    case 0:
        o->b04++;
        o->step = 0;
        o->state = 0;
        break;
    case 1:
        switch (o->step) {
        case 0:
            if (GCD.bce05 == 0xff) break;
            if ((unsigned short)((*(Fix16 **)&PLAYER.obj.h)->p.whole - 0x82) >= 0x28) break;
            if (PLAYER.obj.y.p.whole != -0x3d) break;
            if (GVARS.useItemPending != 0 && GVARS.useItemId == 0x3e) {
                o->step = 2;
                o->state = 0;
                break;
            }
            if ((*(volatile unsigned short *)&GV6.s70 & 0x1000) && (SPAD.s1fc & 0x20)) {
                GVARS.b3e = 1;
                o->step = 1;
                o->state = 0;
            }
            break;
        case 1:
            brokenStoneGearsTalk(o);
            break;
        case 2:
            brokenStoneGearsRepair(o);
            break;
        }
        break;
    case 2:
        o->b04 = 3;
        break;
    case 3:
        PoolFree_1F800210(o);
        break;
    }
}
#else
#include "spad.h"
#include "gcd.h"
#include "gv6.h"
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"

extern void brokenStoneGearsTalk(TObj *);
extern void brokenStoneGearsRepair(TObj *);
extern void PoolFree_1F800210(TObj *);

/* Controller of the broken stone gears. */
void updateBrokenStoneGearsNpc(TObj *o)
{
    switch (o->b04) {
    case 0:
        o->b04++;
        o->step = 0;
        o->state = 0;
        break;
    case 1:
        switch (o->step) {
        case 0:
            if (GCD.bce05 == 0xff) break;
            if ((unsigned short)((*(Fix16 **)&PLAYER.obj.h)->p.whole - 0x82) >= 0x28) break;
            if (PLAYER.obj.y.p.whole != -0x3d) break;
            if (GVARS.useItemPending != 0 && GVARS.useItemId == 0x3e) {
                o->step = 2;
                o->state = 0;
                break;
            }
            if ((*(volatile unsigned short *)&GV6.s70 & 0x10) && (SPAD.s1fc & 0x2000)) {
                GVARS.b3e = 1;
                o->step = 1;
                o->state = 0;
            }
            break;
        case 1:
            brokenStoneGearsTalk(o);
            break;
        case 2:
            brokenStoneGearsRepair(o);
            break;
        }
        break;
    case 2:
        o->b04 = 3;
        break;
    case 3:
        PoolFree_1F800210(o);
        break;
    }
}
#endif
