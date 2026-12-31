// FUNC 800fc240 468 X004
// MATCHING 800fc240 468
// VERSION BETA_980203 x00 80100854 464
#if defined(VERSION_BETA_980203)
// Beta version of PAL x004 800FC240 (playerHurtCheckFastFall.c): PAL C of src/x004/playerHurtCheckFastFall.c (playerHurtCheckFastFall, twin score 1.093), edited (tools/jp_autofix.py edits) [-O2 -G0] (tools/demo_sweep.py)
#include "gcd.h"
#include "gvars.h"
#include "TOBJ.H"
#include "gamestate.h"

extern unsigned char *PLAYER_EXT;

/* Makes a hurt player who falls fast go back to normal falling, or to swimming in rooms with water. */
int playerHurtCheckFastFall(TObj *o)
{
    short r;

    if (GVARS.hurtState != 0) {
        return 0;
    }
    if (o->velY < 0x680) {
        return 0;
    }
    PLAYER_EXT[8] = 0;
    o->active = 3;
    *(short *)((char *)o + 0xd4) = 0x8c;
    *(short *)((char *)o + 0xb2) = 0;
    o->b04 = 1;
    if ((*(int*)&GAME.selectedArea) == 0x2000e) {
        o->step = 0x3e;
        o->state = 0;
            o->substep = 0;
    } else if (((*(int*)&GAME.selectedArea) & 0x3ffff) == 0x3000a) {
        r = 0;
        if (GAME.purifiedAreas & 0x40) {
            if (o->y.p.whole >= -0x8b) {
                r = 1;
                o->w56 = -0x8c;
                if (o->y.p.whole >= -0x7b) {
                    if (GCD.bce3d == 0xff) {
                        r = 2;
                    } else {
                        o->y.p.whole = -0x8c;
                    }
                }
            }
        } else {
            if (o->y.p.whole >= -0x3bf) {
                r = 1;
                o->w56 = -0x3c0;
                if (o->y.p.whole >= -0x3af) {
                    if (GCD.bce3d == 0xff) {
                        r = 2;
                    } else {
                        o->y.p.whole = -0x3c0;
                    }
                }
            }
        }
        switch (r) {
        case 0:
            o->b9c = 2;
            *(unsigned char *)&o->wac = 1;
            o->step = 2;
            o->state = 3;
            o->substep = 0;
            break;
        case 1:
            o->step = 0x3d;
            o->state = 0;
            o->substep = 0;
            break;
        case 2:
            o->step = 0x3e;
            o->state = 0;
            o->substep = 0;
            break;
        default:
            return 1;
        }
    } else {
        o->b9c = 2;
        *(unsigned char *)&o->wac = 1;
        o->step = 2;
        o->state = 3;
        o->substep = 0;
    }
    return 1;
}
#else
#include "gcd.h"
#include "gvars.h"
#include "TOBJ.H"
#include "gamestate.h"

extern unsigned char *PLAYER_EXT;

/* Makes a hurt player who falls fast go back to normal falling, or to swimming in rooms with water. */
int playerHurtCheckFastFall(TObj *o)
{
    short r;

    if (GVARS.hurtState != 0) {
        return 0;
    }
    if (o->velY < 0x680) {
        return 0;
    }
    PLAYER_EXT[8] = 0;
    *((unsigned char *)o + 0xd1) = 0;
    o->active = 3;
    *(short *)((char *)o + 0xe0) = 0x8c;
    *(short *)((char *)o + 0xb2) = 0;
    o->b04 = 1;
    if ((*(int*)&GAME.selectedArea) == 0x2000e) {
        o->step = 0x3e;
        o->state = 0;
            o->substep = 0;
    } else if (((*(int*)&GAME.selectedArea) & 0x3ffff) == 0x3000a) {
        r = 0;
        if (GAME.purifiedAreas & 0x40) {
            if (o->y.p.whole >= -0x8b) {
                r = 1;
                o->w56 = -0x8c;
                if (o->y.p.whole >= -0x7b) {
                    if (GCD.bce3d == 0xff) {
                        r = 2;
                    } else {
                        o->y.p.whole = -0x8c;
                    }
                }
            }
        } else {
            if (o->y.p.whole >= -0x3bf) {
                r = 1;
                o->w56 = -0x3c0;
                if (o->y.p.whole >= -0x3af) {
                    if (GCD.bce3d == 0xff) {
                        r = 2;
                    } else {
                        o->y.p.whole = -0x3c0;
                    }
                }
            }
        }
        switch (r) {
        case 0:
            o->b9c = 2;
            *(unsigned char *)&o->wac = 1;
            o->step = 2;
            o->state = 3;
            o->substep = 0;
            break;
        case 1:
            o->step = 0x3d;
            o->state = 0;
            o->substep = 0;
            break;
        case 2:
            o->step = 0x3e;
            o->state = 0;
            o->substep = 0;
            break;
        default:
            return 1;
        }
    } else {
        o->b9c = 2;
        *(unsigned char *)&o->wac = 1;
        o->step = 2;
        o->state = 3;
        o->substep = 0;
    }
    return 1;
}
#endif
