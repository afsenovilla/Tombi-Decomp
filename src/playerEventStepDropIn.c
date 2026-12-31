// FUNC 8010a9f4 668 X000
// MATCHING 8010a9f4 668
// VERSION SLPS_01144 x00 8010A4E8 668
#if defined(VERSION_SLPS_01144)
// Japanese version of PAL x000 8010A9F4 (playerEventStepDropIn.c): 242 -> 226.
#include "TOBJ.H"
extern void playerReleaseBittenAndClearFlags(TObj *);
extern void AnimJump(TObj *, int);
extern void spawnPlayerPoolType13Object(TObj *, int, int);
extern TObj *allocObjectLayer2(void);
extern void AnimAdvance(TObj *);
extern void ObjAddVelY7E(TObj *);
extern void probeSidesAndApplyTileResponse(TObj *, int, int);
extern void SfxPlay3(int, int);
extern TObj *PLAYER_EXT;
extern char PLAYER_FALL_ANIM[];
extern char PLAYER_IDLE_ANIM[];
extern int GAME[];
extern unsigned char DAT_8009c942;
extern unsigned char DAT_8009c93f;
extern unsigned char GVARS_PLAYER_LANDED[];
extern unsigned char GAME_PLAYER_MODE[];
extern unsigned char DAT_8009cff9;
extern unsigned char DAT_8009c942b[];
extern unsigned char DAT_8009c93fb[];
extern unsigned char SLOPE_TILT_TABLE[];

/* Event step of the player: falls from above into the room and lands. */
void playerEventStepDropIn(TObj *o)
{
    TObj *p;
    TObj *q;

    switch (o->state) {
    case 0:
        o->active = 5;
        o->d8c = 0;
        PLAYER_EXT->timer = 0;
        *(unsigned char *)&PLAYER_EXT->w08 = 0;
        PLAYER_EXT->animFrame = 0xffff;
        *(unsigned short *)&PLAYER_EXT->movetab = 0xffff;
        *((unsigned short *)&PLAYER_EXT->movetab + 1) = 0xffff;
        o->ba4 = 0;
        o->ba5 = 0;
        o->b9c = 2;
        *(unsigned char *)&o->wac = 0;
        o->ba7 = 0;
        o->wb2 = 0;
        o->velX = 0;
        o->velY = 0x1000;
        PLAYER_EXT->timer = 0;
        o->wb2 = 0;
        o->velX = 0;
        o->d8c = 0;
        o->visible = 1;
        o->w22 = 0;
        playerReleaseBittenAndClearFlags(o);
        o->anim = PLAYER_FALL_ANIM;
        AnimJump(o, 3);
        DAT_8009c942 = 1;
        DAT_8009c93f = 1;
        if (GAME[0] == 0x30000) spawnPlayerPoolType13Object(o, 0, 0);
        o->state++;
        if (DAT_8009cff9 != 0) {
            p = allocObjectLayer2();
            if (p != 0) {
                p->active = 2;
                p->type = 0x54;
                p->subtype = 1;
            }
            o->state = 3;
        }
        break;
    case 1:
        AnimAdvance(o);
        *(unsigned char *)&PLAYER_EXT->w08 = 1;
        o->b9e = 0;
        o->wb0 = 0;
        o->wb6 = 0;
        o->velY -= 0x3000;
        if (o->velY < 0x200) o->velY = 0x200;
        ObjAddVelY7E(o);
        if (o->y.p.whole >= *(short *)((char *)o + 0xe2)) {
            o->y.p.whole = *(short *)((char *)o + 0xe2);
            o->velX = 0;
            o->velY = 0;
            o->active = 4;
            probeSidesAndApplyTileResponse(o, 4, 0);
            o->anim = PLAYER_IDLE_ANIM;
            AnimJump(o, 0);
            SfxPlay3(0x1c, 0x7f);
            o->state++;
        }
        break;
    case 2:
        o->d8c = 0;
        o->active = 1;
        o->b04 = 1;
        o->step = 0;
        o->state = 0;
        o->d8c = SLOPE_TILT_TABLE[o->wb0];
        GVARS_PLAYER_LANDED[0] = 1;
        GAME_PLAYER_MODE[0] = 0;
        DAT_8009c942b[0] = 0;
        DAT_8009c93fb[0] = 0;
        break;
    }
}
#else
#include "TOBJ.H"
extern void playerReleaseBittenAndClearFlags(TObj *);
extern void AnimJump(TObj *, int);
extern void spawnPlayerPoolType13Object(TObj *, int, int);
extern TObj *allocObjectLayer2(void);
extern void AnimAdvance(TObj *);
extern void ObjAddVelY7E(TObj *);
extern void probeSidesAndApplyTileResponse(TObj *, int, int);
extern void SfxPlay3(int, int);
extern TObj *PLAYER_EXT;
extern char PLAYER_FALL_ANIM[];
extern char PLAYER_IDLE_ANIM[];
extern int GAME[];
extern unsigned char DAT_8009c942;
extern unsigned char DAT_8009c93f;
extern unsigned char GVARS_PLAYER_LANDED[];
extern unsigned char GAME_PLAYER_MODE[];
extern unsigned char DAT_8009cff9;
extern unsigned char DAT_8009c942b[];
extern unsigned char DAT_8009c93fb[];
extern unsigned char SLOPE_TILT_TABLE[];

/* Event step of the player: falls from above into the room and lands. */
void playerEventStepDropIn(TObj *o)
{
    TObj *p;
    TObj *q;

    switch (o->state) {
    case 0:
        o->active = 5;
        o->d8c = 0;
        PLAYER_EXT->timer = 0;
        *(unsigned char *)&PLAYER_EXT->w08 = 0;
        PLAYER_EXT->animFrame = 0xffff;
        *(unsigned short *)&PLAYER_EXT->movetab = 0xffff;
        *((unsigned short *)&PLAYER_EXT->movetab + 1) = 0xffff;
        o->ba4 = 0;
        o->ba5 = 0;
        o->b9c = 2;
        *(unsigned char *)&o->wac = 0;
        o->ba7 = 0;
        o->wb2 = 0;
        o->velX = 0;
        o->velY = 0x1000;
        PLAYER_EXT->timer = 0;
        o->wb2 = 0;
        o->velX = 0;
        o->d8c = 0;
        o->visible = 1;
        o->w22 = 0;
        playerReleaseBittenAndClearFlags(o);
        o->anim = PLAYER_FALL_ANIM;
        AnimJump(o, 3);
        DAT_8009c942 = 1;
        DAT_8009c93f = 1;
        if (GAME[0] == 0x30000) spawnPlayerPoolType13Object(o, 0, 0);
        o->state++;
        if (DAT_8009cff9 != 0) {
            p = allocObjectLayer2();
            if (p != 0) {
                p->active = 2;
                p->type = 0x54;
                p->subtype = 1;
            }
            o->state = 3;
        }
        break;
    case 1:
        AnimAdvance(o);
        *(unsigned char *)&PLAYER_EXT->w08 = 1;
        o->b9e = 0;
        o->wb0 = 0;
        o->wb6 = 0;
        o->velY -= 0x3000;
        if (o->velY < 0x200) o->velY = 0x200;
        ObjAddVelY7E(o);
        if (o->y.p.whole >= *(short *)((char *)o + 0xf2)) {
            o->y.p.whole = *(short *)((char *)o + 0xf2);
            o->velX = 0;
            o->velY = 0;
            o->active = 4;
            probeSidesAndApplyTileResponse(o, 4, 0);
            o->anim = PLAYER_IDLE_ANIM;
            AnimJump(o, 0);
            SfxPlay3(0x1c, 0x7f);
            o->state++;
        }
        break;
    case 2:
        o->d8c = 0;
        o->active = 1;
        o->b04 = 1;
        o->step = 0;
        o->state = 0;
        o->d8c = SLOPE_TILT_TABLE[o->wb0];
        GVARS_PLAYER_LANDED[0] = 1;
        GAME_PLAYER_MODE[0] = 0;
        DAT_8009c942b[0] = 0;
        DAT_8009c93fb[0] = 0;
        break;
    }
}
#endif
