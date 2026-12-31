// FUNC 8002c238 516 MAIN0
// MATCHING 8002c238 516
// VERSION SLPS_01144 slps01144 8002CE10 516
// VERSION BETA_980203 beta980203 8002E458 516
#if defined(VERSION_SLPS_01144)
// Japanese version of PAL main0 8002C238 (poolType12FollowPlayerStep.c): 71 -> 85.
#include "TOBJ.H"
extern unsigned char PLAYER_VISIBLE;
extern unsigned char PLAYER_SUBSTATE;
extern short PLAYER_VEL_Y;
extern unsigned char DAT_800a60d4;
extern void *POOL_TYPE12_ANIM;
extern void *DAT_80014740;
extern unsigned short *PLAYER_ANIM[];
extern int DAT_800a60c4;
extern unsigned short PLAYER_ANIM_FRAME;
extern Fix16 *PLAYER_H[];
extern Fix16 *PLAYER_D[];
extern unsigned short PLAYER_Y[];
extern unsigned char DAT_800a6047[];
extern unsigned char PLAYER_DRAW_DEPTH[];
extern signed char DAT_80011eb4[];
extern unsigned char DAT_80011dad[];
extern unsigned char DAT_800a6101[];
extern void AnimLoadDuration(TObj *);

/* Type 0x12 effect, subtype 1: follows the player with an animation that depends on their jump. */
void poolType12FollowPlayerStep(TObj *o)
{
    int d;
    o->d8c = 0;
    o->visible = PLAYER_VISIBLE;
    if (PLAYER_SUBSTATE == 2 && PLAYER_VEL_Y >= -0xc7 && DAT_800a60d4 != 0) {
        o->anim = POOL_TYPE12_ANIM;
        AnimLoadDuration(o);
        if (PLAYER_VEL_Y > 0 && *PLAYER_ANIM[0] == 0x55)
            o->d8c = DAT_800a60c4;
    } else if (PLAYER_SUBSTATE == 4 && PLAYER_VEL_Y >= -0xc7) {
        o->anim = POOL_TYPE12_ANIM;
        AnimLoadDuration(o);
        if (PLAYER_VEL_Y > 0)
            o->d8c = DAT_800a60c4;
    } else {
        o->anim = DAT_80014740;
        AnimLoadDuration(o);
        d = DAT_800a60c4;
        o->d8c = (unsigned char)((PLAYER_ANIM_FRAME & 1) ? d - 0x20 : d + 0x20);
    }
    o->h->p.whole = PLAYER_H[0]->p.whole;
    o->y.p.whole = PLAYER_Y[0] + 4;
    o->d->p.whole = PLAYER_D[0]->p.whole;
    o->b0f = DAT_800a6047[0] + 1;
    o->b0f = PLAYER_DRAW_DEPTH[0] + DAT_80011dad[DAT_80011eb4[*PLAYER_ANIM[0]] * 4];
    if (DAT_800a6101[0] == 0)
        o->b04 = 3;
}
#elif defined(VERSION_BETA_980203)
// Beta version of PAL main0 8002C238 (poolType12FollowPlayerStep.c): SLPS_01144 branch of src/poolType12FollowPlayerStep.c [-O2 -G0] (tools/demo_sweep.py)
// Japanese version of PAL main0 8002C238 (poolType12FollowPlayerStep.c): 71 -> 85.
#include "TOBJ.H"
extern unsigned char PLAYER_VISIBLE;
extern unsigned char PLAYER_SUBSTATE;
extern short PLAYER_VEL_Y;
extern unsigned char DAT_800a60d4;
extern void *POOL_TYPE12_ANIM;
extern void *DAT_80014740;
extern unsigned short *PLAYER_ANIM[];
extern int DAT_800a60c4;
extern unsigned short PLAYER_ANIM_FRAME;
extern Fix16 *PLAYER_H[];
extern Fix16 *PLAYER_D[];
extern unsigned short PLAYER_Y[];
extern unsigned char DAT_800a6047[];
extern unsigned char PLAYER_DRAW_DEPTH[];
extern signed char DAT_80011eb4[];
extern unsigned char DAT_80011dad[];
extern unsigned char DAT_800a6101[];
extern void AnimLoadDuration(TObj *);

/* Type 0x12 effect, subtype 1: follows the player with an animation that depends on their jump. */
void poolType12FollowPlayerStep(TObj *o)
{
    int d;
    o->d8c = 0;
    o->visible = PLAYER_VISIBLE;
    if (PLAYER_SUBSTATE == 2 && PLAYER_VEL_Y >= -0xc7 && DAT_800a60d4 != 0) {
        o->anim = POOL_TYPE12_ANIM;
        AnimLoadDuration(o);
        if (PLAYER_VEL_Y > 0 && *PLAYER_ANIM[0] == 0x55)
            o->d8c = DAT_800a60c4;
    } else if (PLAYER_SUBSTATE == 4 && PLAYER_VEL_Y >= -0xc7) {
        o->anim = POOL_TYPE12_ANIM;
        AnimLoadDuration(o);
        if (PLAYER_VEL_Y > 0)
            o->d8c = DAT_800a60c4;
    } else {
        o->anim = DAT_80014740;
        AnimLoadDuration(o);
        d = DAT_800a60c4;
        o->d8c = (unsigned char)((PLAYER_ANIM_FRAME & 1) ? d - 0x20 : d + 0x20);
    }
    o->h->p.whole = PLAYER_H[0]->p.whole;
    o->y.p.whole = PLAYER_Y[0] + 4;
    o->d->p.whole = PLAYER_D[0]->p.whole;
    o->b0f = DAT_800a6047[0] + 1;
    o->b0f = PLAYER_DRAW_DEPTH[0] + DAT_80011dad[DAT_80011eb4[*PLAYER_ANIM[0]] * 4];
    if (DAT_800a6101[0] == 0)
        o->b04 = 3;
}
#else
#include "TOBJ.H"
extern unsigned char PLAYER_VISIBLE;
extern unsigned char PLAYER_SUBSTATE;
extern short PLAYER_VEL_Y;
extern unsigned char DAT_800a60d4;
extern void *POOL_TYPE12_ANIM;
extern void *DAT_80014740;
extern unsigned short *PLAYER_ANIM[];
extern int DAT_800a60c4;
extern unsigned short PLAYER_ANIM_FRAME;
extern Fix16 *PLAYER_H[];
extern Fix16 *PLAYER_D[];
extern unsigned short PLAYER_Y[];
extern unsigned char DAT_800a6047[];
extern unsigned char PLAYER_DRAW_DEPTH[];
extern signed char DAT_80011eb4[];
extern unsigned char DAT_80011dad[];
extern unsigned char DAT_800a6101[];
extern void AnimLoadDuration(TObj *);

/* Type 0x12 effect, subtype 1: follows the player with an animation that depends on their jump. */
void poolType12FollowPlayerStep(TObj *o)
{
    int d;
    o->d8c = 0;
    o->visible = PLAYER_VISIBLE;
    if (PLAYER_SUBSTATE == 2 && PLAYER_VEL_Y >= -0xc7 && DAT_800a60d4 != 0) {
        o->anim = POOL_TYPE12_ANIM;
        AnimLoadDuration(o);
        if (PLAYER_VEL_Y > 0 && *PLAYER_ANIM[0] == 0x47)
            o->d8c = DAT_800a60c4;
    } else if (PLAYER_SUBSTATE == 4 && PLAYER_VEL_Y >= -0xc7) {
        o->anim = POOL_TYPE12_ANIM;
        AnimLoadDuration(o);
        if (PLAYER_VEL_Y > 0)
            o->d8c = DAT_800a60c4;
    } else {
        o->anim = DAT_80014740;
        AnimLoadDuration(o);
        d = DAT_800a60c4;
        o->d8c = (unsigned char)((PLAYER_ANIM_FRAME & 1) ? d - 0x20 : d + 0x20);
    }
    o->h->p.whole = PLAYER_H[0]->p.whole;
    o->y.p.whole = PLAYER_Y[0] + 4;
    o->d->p.whole = PLAYER_D[0]->p.whole;
    o->b0f = DAT_800a6047[0] + 1;
    o->b0f = PLAYER_DRAW_DEPTH[0] + DAT_80011dad[DAT_80011eb4[*PLAYER_ANIM[0]] * 4];
    if (DAT_800a6101[0] == 0)
        o->b04 = 3;
}
#endif
