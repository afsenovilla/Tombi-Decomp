// FUNC 800fc414 3908 X000
// MATCHING 800fc414 3908
// VERSION SLPS_01144 x00 800FC074 3540
#if defined(VERSION_SLPS_01144)
#include "gcd.h"
#include "gvars.h"
#include "TOBJ.H"
#include "raw7.h"
#include "gamestate.h"

typedef struct {
    unsigned char b0;
    unsigned char p1[7];
    unsigned char b8;
    unsigned char p9[0x20 - 9];
    short t20;
    unsigned char p22[0x2c - 0x22];
    unsigned short w2c;
    unsigned short w2e;
} P800FC414;

extern P800FC414 *PLAYER_EXT;
extern unsigned char D_8009C960b[];
extern unsigned char SLOPE_TILT_TABLE[];
extern char MOVE_TABLE_1[];
extern char PLAYER_IDLE_ANIM[];
extern void ObjSetAnimFromTable(TObj *);
extern void AnimJump(TObj *, int);
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern void applyAnimVelocityX(TObj *, int);
extern void ObjAddVelY7E(TObj *);
extern void ObjGravityStep(TObj *);
extern short playerHurtCheckFastFall(TObj *);
extern short TileCollideAt(TObj *, int, int);
extern short probeSidesAndApplyTileResponse(TObj *, int, int);
extern void playerHandleHazardContact(TObj *, int);

#define SETANIM_IF(n) \
    PLAYER_EXT->w2c = n; \
    if (PLAYER_EXT->w2e != n) { \
        PLAYER_EXT->w2c = n; \
        ObjSetAnimFromTable(o); \
        AnimJump(o, 0); \
        PLAYER_EXT->w2e = PLAYER_EXT->w2c; \
    }

#define ADD7C() \
    if ((*(unsigned char*)((char*)&o->wac + 1)) == 0) \
        o->y.raw += 0x7c000;

#define LAND() \
    SETANIM_IF(0x3b);

#define GROUND() \
    ObjGravityStep(o); \
    ObjAddVelY7E(o); \
    if (playerHurtCheckFastFall(o)) \
        return; \
    if (TileCollideAt(o, o->h->p.whole, o->y.p.whole)) { \
        o->b69 = 1; \
        o->velY = 0; \
        o->b9c = 0; \
    }

#define TURN() { \
    unsigned char x; unsigned int c; short d; unsigned short u; \
    x = SLOPE_TILT_TABLE[o->wb0]; \
    c = (unsigned char)(x - o->d8c); \
    d = c; \
    if (d == 0) return; \
    u = c; \
    if (u < 0x80) { \
        if (d >= 4) o->d8c = o->d8c + 4; \
        else if (d >= 2) o->d8c = o->d8c + 2; \
        else o->d8c = o->d8c + 1; \
    } else { \
        if (d < 0xfd) o->d8c = o->d8c - 4; \
        else if (d < 0xff) o->d8c = o->d8c - 2; \
        else o->d8c = o->d8c - 1; \
    } \
    o->d8c = *(unsigned char *)&o->d8c; }

/* The player starts to fall. */
static __inline__ int fall(TObj *o)
{
    (*(unsigned char*)((char*)&o->wac + 1)) = 0;
    probeSidesAndApplyTileResponse(o, 0, 0);
    if ((o->b69 | o->b9c | o->b9e | o->b9f | o->bbe) == 0) {
        (*(unsigned char*)((char*)&o->wac + 1)) = 1;
        o->velY += 0x223;
        o->y.raw += o->velY << 8;
        PLAYER_EXT->t20 = 0x21;
        if (o->velY >= 0x447) {
            (*(unsigned char*)((char*)&o->wac + 1)) = 0;
            o->velY = 0;
            o->b9c = 2;
            U8(o, 0xc3) = 0;
            o->d8c = 0;
            return 1;
        }
    } else {
        o->velY = 0;
        o->b9c = 0;
    }
    return 0;
}

/* Last part of every hurt step: the player tumbles, lands and gets up. */
void func_800FC074(TObj *o)
{
    int t, v;
    short r;

    switch (o->substep) {
    case 0:
        o->movetab = MOVE_TABLE_1;
        o->d8c = 0;
        o->timer = 0x19;
        o->velX = 0;
        o->velY = 0;
        SETANIM_IF(0x10);
        o->substep++;
    case 1:
        if (o->timer != 0)
            o->timer--;
        AnimAdvance(o);
        applyAnimVelocityX(o, (o->animFrame & 1) ^ 1);
        {
            int d0 = o->d8c;
            if (o->animFrame & 1)
                t = (d0 - 0x10) & 0xff;
            else
                t = (d0 + 0x10) & 0xff;
        }
        o->d8c = t;
        if (o->ba6 != 0) {
            o->d8c = 0;
            LAND();
            o->timer = 10;
            o->substep++;
            break;
        }
        if (o->b69 == 0) {
            ObjGravityStep(o);
            ObjAddVelY7E(o);
            if (playerHurtCheckFastFall(o))
                return;
            if (TileCollideAt(o, o->h->p.whole, o->y.p.whole)) {
                o->b69 = 1;
                o->velY = 0;
                o->b9c = 0;
            }
        } else {
            ADD7C();
            if (o->timer == 0) {
                o->d8c = 0;
                LAND();
                o->timer = 10;
                o->substep++;
            } else {
                playerHandleHazardContact(o, 0);
            }
            fall(o);
        }
        break;
    case 2:
        AnimAdvance(o);
        if (o->timer != 0 && --o->timer <= 0)
            o->substep++;
        if (o->b69 == 0) {
            GROUND();
        } else {
            ADD7C();
            fall(o);
        }
        TURN();
        break;
    case 3:
        if (o->b69 == 0) {
            GROUND();
        } else {
            ADD7C();
            fall(o);
        }
        if (GVARS.hurtState == 0) {
            *(unsigned char *)&o->wac = 0;
            o->wb2 = 0;
            o->velX = 0;
            o->velY = 0;
            SETANIM_IF(0x3d);
            o->substep++;
        } else {
            SETANIM_IF(0x3c);
            o->timer = 0x1e;
            o->substep = 5;
        }
        TURN();
        break;
    case 4:
        if (o->b69 == 0) {
            GROUND();
        } else {
            ADD7C();
            ObjGravityStep(o);
            if (probeSidesAndApplyTileResponse(o, 0, 0)) {
                o->b69 = 1;
                o->velY = 0;
            }
            if (playerHurtCheckFastFall(o))
                return;
            if (AnimAdvance(o)) {
                PLAYER_EXT->b8 = 0;
                o->active = 3;
                S16(o, 0xd0) = 0x8c;
                S16(o, 0xb2) = 0;
                o->b04 = 1;
                if ((*(int*)&GAME.selectedArea) == 0x2000e) {
                    o->step = 0x3e;
                    o->state = 0;
                    o->substep = 0;
                } else if (((*(int*)&GAME.selectedArea) & 0x3ffff) == 0x3000a) {
                    r = 0;
                    if (GAME.purifiedAreas & 0x40) {
                        if (o->y.p.whole > -0x8c) {
                            r = 1;
                            o->w56 = -0x8c;
                            if (o->y.p.whole > -0x7c) {
                                if (GCD.bce3d == 0xff)
                                    r = 2;
                                else
                                    o->y.p.whole = -0x8c;
                            }
                        }
                    } else {
                        if (o->y.p.whole > -0x3c0) {
                            r = 1;
                            o->w56 = -0x3c0;
                            if (o->y.p.whole > -0x3b0) {
                                if (GCD.bce3d == 0xff)
                                    r = 2;
                                else
                                    o->y.p.whole = -0x3c0;
                            }
                        }
                    }
                    switch (r) {
                    case 1:
                        o->step = 0x3d;
                        o->state = 0;
                        o->substep = 0;
                        break;
                    case 0:
                        goto reset;
                    case 2:
                        o->step = 0x3e;
                        o->state = 0;
                        o->substep = 0;
                        break;
                    }
                } else {
                reset:
                    o->anim = PLAYER_IDLE_ANIM;
                    AnimLoadDuration(o);
                    o->step = 0;
                    o->state = 0;
                    o->substep = 0;
                }
            }
            fall(o);
        }
        TURN();
        break;
    case 5:
        o->visible = 1;
        AnimAdvance(o);
        if (o->b69 == 0) {
            GROUND();
        } else {
            ObjGravityStep(o);
            if (probeSidesAndApplyTileResponse(o, 0, 0)) {
                o->b69 = 1;
                o->velY = 0;
            }
            if (playerHurtCheckFastFall(o))
                return;
            ADD7C();
            fall(o);
        }
        if (--o->timer == 0) {
            D_8009C960b[0x951] = 0;
            GCD.bcf06 = 0;
            if (*(unsigned short *)D_8009C960b != 10 || *(unsigned short *)(D_8009C960b + 2) != 0)
                GVARS.hurtState = 2;
            o->substep++;
        }
        TURN();
        break;
    case 6:
        if (o->b69 == 0) {
            GROUND();
        } else {
            ADD7C();
            fall(o);
        }
        break;
    }
}
#else
#include "gcd.h"
#include "gvars.h"
#include "TOBJ.H"
#include "raw7.h"
#include "gamestate.h"

typedef struct {
    unsigned char b0;
    unsigned char p1[7];
    unsigned char b8;
    unsigned char p9[0x20 - 9];
    short t20;
    unsigned char p22[0x2c - 0x22];
    unsigned short w2c;
    unsigned short w2e;
} P800FC414;

extern P800FC414 *PLAYER_EXT;
extern unsigned char D_8009C960b[];
extern unsigned char SLOPE_TILT_TABLE[];
extern char MOVE_TABLE_1[];
extern char PLAYER_IDLE_ANIM[];
extern void ObjSetAnimFromTable(TObj *);
extern void AnimJump(TObj *, int);
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern void applyAnimVelocityX(TObj *, int);
extern void ObjAddVelY7E(TObj *);
extern void ObjGravityStep(TObj *);
extern short playerHurtCheckFastFall(TObj *);
extern short TileCollideAt(TObj *, int, int);
extern short probeSidesAndApplyTileResponse(TObj *, int, int);
extern void playerHandleHazardContact(TObj *, int);

#define SETANIM_IF(n) \
    PLAYER_EXT->w2c = n; \
    if (PLAYER_EXT->w2e != n) { \
        PLAYER_EXT->w2c = n; \
        ObjSetAnimFromTable(o); \
        AnimJump(o, 0); \
        PLAYER_EXT->w2e = PLAYER_EXT->w2c; \
    }

#define ADD7C() \
    if ((*(unsigned char*)((char*)&o->wac + 1)) == 0) \
        o->y.raw += 0x7c000;

#define LAND() \
    if (U8(o, 0xd1) == 1) { \
        SETANIM_IF(0x55); \
    } else { \
        SETANIM_IF(0x3b); \
    }

#define GROUND() \
    ObjGravityStep(o); \
    ObjAddVelY7E(o); \
    if (playerHurtCheckFastFall(o)) \
        return; \
    if (TileCollideAt(o, o->h->p.whole, o->y.p.whole)) { \
        o->b69 = 1; \
        o->velY = 0; \
        o->b9c = 0; \
    }

#define TURN() { \
    unsigned char x; unsigned int c; short d; unsigned short u; \
    x = SLOPE_TILT_TABLE[o->wb0]; \
    c = (unsigned char)(x - o->d8c); \
    d = c; \
    if (d == 0) return; \
    u = c; \
    if (u < 0x80) { \
        if (d >= 4) o->d8c = o->d8c + 4; \
        else if (d >= 2) o->d8c = o->d8c + 2; \
        else o->d8c = o->d8c + 1; \
    } else { \
        if (d < 0xfd) o->d8c = o->d8c - 4; \
        else if (d < 0xff) o->d8c = o->d8c - 2; \
        else o->d8c = o->d8c - 1; \
    } \
    o->d8c = *(unsigned char *)&o->d8c; }

/* The player starts to fall. */
static __inline__ int fall(TObj *o)
{
    (*(unsigned char*)((char*)&o->wac + 1)) = 0;
    probeSidesAndApplyTileResponse(o, 0, 0);
    if ((o->b69 | o->b9c | o->b9e | o->b9f | o->bbe) == 0) {
        (*(unsigned char*)((char*)&o->wac + 1)) = 1;
        o->velY += 0x223;
        o->y.raw += o->velY << 8;
        PLAYER_EXT->t20 = 0x21;
        if (o->velY >= 0x447) {
            U8(o, 0xcd) = 0;
            U8(o, 0xce) = 0;
            (*(unsigned char*)((char*)&o->wac + 1)) = 0;
            o->velY = 0;
            o->b9c = 2;
            U8(o, 0xc3) = 0;
            o->d8c = 0;
            return 1;
        }
    } else {
        o->velY = 0;
        o->b9c = 0;
    }
    return 0;
}

/* Last part of every hurt step: the player tumbles, lands and gets up. */
void playerHurtLandRecover(TObj *o)
{
    int t, v;
    short r;

    switch (o->substep) {
    case 0:
        o->movetab = MOVE_TABLE_1;
        o->timer = 0x19;
        o->d8c = 0;
        o->velX = 0;
        o->velY = 0;
        if (U8(o, 0xd1) == 1) {
            SETANIM_IF(0x57);
        } else {
            SETANIM_IF(0x10);
        }
        o->substep++;
    case 1:
        if (o->timer != 0)
            o->timer--;
        AnimAdvance(o);
        applyAnimVelocityX(o, (o->animFrame & 1) ^ 1);
        {
            int d0 = o->d8c;
            if (o->animFrame & 1)
                t = (d0 - 0x10) & 0xff;
            else
                t = (d0 + 0x10) & 0xff;
        }
        o->d8c = t;
        if (o->ba6 != 0) {
            o->d8c = 0;
            LAND();
            o->timer = 10;
            o->substep++;
            break;
        }
        if (o->b69 == 0) {
            ObjGravityStep(o);
            ObjAddVelY7E(o);
            if (o->timer == 0) {
                o->d8c = 0;
                LAND();
                o->timer = 10;
                o->substep++;
            }
            if (playerHurtCheckFastFall(o))
                return;
            if (TileCollideAt(o, o->h->p.whole, o->y.p.whole)) {
                o->b69 = 1;
                o->velY = 0;
                o->b9c = 0;
            }
        } else {
            ADD7C();
            if (o->timer == 0) {
                o->d8c = 0;
                LAND();
                o->timer = 10;
                o->substep++;
            } else {
                playerHandleHazardContact(o, 0);
            }
            fall(o);
        }
        break;
    case 2:
        AnimAdvance(o);
        if (o->timer != 0 && --o->timer <= 0)
            o->substep++;
        if (o->b69 == 0) {
            GROUND();
        } else {
            ADD7C();
            fall(o);
        }
        TURN();
        break;
    case 3:
        if (o->b69 == 0) {
            GROUND();
        } else {
            ADD7C();
            fall(o);
        }
        if (GVARS.hurtState == 0) {
            *(unsigned char *)&o->wac = 0;
            o->wb2 = 0;
            o->velX = 0;
            o->velY = 0;
            SETANIM_IF(0x3d);
            o->substep++;
        } else {
            if (U8(o, 0xd1) == 1) {
                SETANIM_IF(0x56);
            } else {
                SETANIM_IF(0x3c);
            }
            o->timer = 0xb4;
            o->substep = 5;
        }
        TURN();
        break;
    case 4:
        if (o->b69 == 0) {
            GROUND();
        } else {
            ADD7C();
            ObjGravityStep(o);
            if (probeSidesAndApplyTileResponse(o, 0, 0)) {
                o->b69 = 1;
                o->velY = 0;
            }
            if (playerHurtCheckFastFall(o))
                return;
            if (AnimAdvance(o)) {
                PLAYER_EXT->b8 = 0;
                o->active = 3;
                S16(o, 0xe0) = 0x8c;
                U8(o, 0xd1) = 0;
                S16(o, 0xb2) = 0;
                o->b04 = 1;
                if ((*(int*)&GAME.selectedArea) == 0x2000e) {
                    o->step = 0x3e;
                    o->state = 0;
                    o->substep = 0;
                } else if (((*(int*)&GAME.selectedArea) & 0x3ffff) == 0x3000a) {
                    r = 0;
                    if (GAME.purifiedAreas & 0x40) {
                        if (o->y.p.whole > -0x8c) {
                            r = 1;
                            o->w56 = -0x8c;
                            if (o->y.p.whole > -0x7c) {
                                if (GCD.bce3d == 0xff)
                                    r = 2;
                                else
                                    o->y.p.whole = -0x8c;
                            }
                        }
                    } else {
                        if (o->y.p.whole > -0x3c0) {
                            r = 1;
                            o->w56 = -0x3c0;
                            if (o->y.p.whole > -0x3b0) {
                                if (GCD.bce3d == 0xff)
                                    r = 2;
                                else
                                    o->y.p.whole = -0x3c0;
                            }
                        }
                    }
                    switch (r) {
                    case 1:
                        o->step = 0x3d;
                        o->state = 0;
                        o->substep = 0;
                        break;
                    case 0:
                        goto reset;
                    case 2:
                        o->step = 0x3e;
                        o->state = 0;
                        o->substep = 0;
                        break;
                    }
                } else {
                reset:
                    o->anim = PLAYER_IDLE_ANIM;
                    AnimLoadDuration(o);
                    o->step = 0;
                    o->state = 0;
                    o->substep = 0;
                }
            }
            fall(o);
        }
        TURN();
        break;
    case 5:
        o->visible = 1;
        AnimAdvance(o);
        if (o->b69 == 0) {
            GROUND();
        } else {
            ObjGravityStep(o);
            if (probeSidesAndApplyTileResponse(o, 0, 0)) {
                o->b69 = 1;
                o->velY = 0;
            }
            if (playerHurtCheckFastFall(o))
                return;
            ADD7C();
            fall(o);
        }
        if (--o->timer == 0) {
            D_8009C960b[0x951] = 0;
            GCD.bcf06 = 0;
            if (*(unsigned short *)D_8009C960b != 10 || *(unsigned short *)(D_8009C960b + 2) != 0)
                GVARS.hurtState = 2;
            o->substep++;
        }
        TURN();
        break;
    case 6:
        if (o->b69 == 0) {
            GROUND();
        } else {
            ADD7C();
            fall(o);
        }
        break;
    }
}
#endif
