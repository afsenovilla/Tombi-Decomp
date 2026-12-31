// FUNC 80100788 4088 X000
// MATCHING 80100788 4088
// VERSION SLPS_01144 x00 800FFC74 4136
// VERSION BETA_980203 x00 80104820 4072
#if defined(VERSION_SLPS_01144)
extern unsigned char D_8009EE58;
#include "spad.h"
#include "gv6.h"
#include "gvars.h"
/* Player step dispatcher. turn(): the d8c store written in every leaf (cross-jumping shares only the store
   tail, as in the game); chk() is a macro so the step constant is loaded at the compare; dirC/dirD store
   animFrame per leaf (game reloads it afterwards). */
#include "TOBJ.H"
#include "raw7.h"
#include "gamestate.h"
extern unsigned char GAME_PLAYER_MODE[];  /* [0]: keeps the store before the animFrame accesses */
extern unsigned char *PLAYER_EXT;
extern unsigned char SLOPE_TILT_TABLE[];
extern void playerStepIdle(TObj *);
extern void playerStepWalk(TObj *);
extern void playerTryAttack(TObj *, int);
extern void playerStepJump(TObj *);
extern void playerStepWeaponAttack(TObj *);
extern void playerStepAirWeaponAttack(TObj *);
extern void playerStepSpinOnObject(TObj *);
extern void playerStepSwingFromObject(TObj *);
extern void playerStepFlipOntoObject(TObj *);
extern void playerStepClingToObject(TObj *);
extern void playerStepSpinRelease(TObj *);
extern void playerStepAttackJump(TObj *);
extern void playerStepPerchLeap(TObj *);
extern void playerStepFlipOntoPerch(TObj *);
extern void playerStepClimb(TObj *);
extern void playerStepBitten(TObj *);
extern void playerStepBittenJump(TObj *);
extern void playerStepSlopeSlide(TObj *);
extern void playerStepLaneShiftFall(TObj *);
extern void playerStepLaneJump(TObj *);
extern void playerStepSkidStop(TObj *);
extern void playerStepRiseToCeiling(TObj *);
extern void playerStepVerticalJump(TObj *);
extern void playerStepSlideDownSurface(TObj *);
extern void playerStepClingWeaponAttack(TObj *);
extern void playerStepSlideSteer(TObj *);
extern void playerStepPush(TObj *);
extern void playerStepPerchIdle(TObj *);
extern void FUN_801237e4(TObj *);
extern void FUN_80121b58(TObj *);
extern void playerStepDepthShift(TObj *);
extern void FUN_80121790(TObj *);
extern void FUN_80122410(TObj *);
extern void playerStepClimbObject(TObj *);
extern void FUN_8011d7e0(TObj *);
extern void FUN_8011e688(TObj *);
extern void FUN_8011de64(TObj *);
extern void FUN_8011e0d8(TObj *);
extern void FUN_80121d6c(TObj *);
extern void FUN_80122044(TObj *);
extern void playerStepItemReactionA(TObj *);
extern void playerStepItemReactionB(TObj *);
extern void playerCheckGroundAndFall(TObj *);
extern void playerStep2EByArea(TObj *);
extern void playerStepUseItem(TObj *);
extern void playerStepWalkIntoDepth(TObj *);
extern void playerStepRopeSwing(TObj *);
extern void FUN_8011e358(TObj *);
extern void FUN_8011e6b0(TObj *);
extern void playerStepThrownOffBite(TObj *);
extern void FUN_8011eae8(TObj *);
extern void playerStepRopeJumpOff(TObj *, int);
extern void FUN_8011dc0c(TObj *);
extern void func_80101F30(TObj *);
extern void FUN_8011d9a4(TObj *);
extern void playerStep3CByArea(TObj *);
extern void playerStepSwim(TObj *);
extern void playerSwimDirFromPad(TObj *);
extern void playerStepSwimUnderwater(TObj *);
extern void FUN_8011b330(TObj *);
extern void playerStepGrabbedStruggle(TObj *);
extern void FUN_8011b7d4(TObj *);
extern void playerStepWaterJumpOut(TObj *);
extern void playerStepSwimSpin(TObj *);
extern void playerStepSuperJump(TObj *);
extern void FUN_8011beac(TObj *);
extern void FUN_8011b170(TObj *);
extern void playerStep48ByArea(TObj *);
extern void objCollideSideWalls(TObj *);
extern void playerHandleHazardContact(TObj *, int);
extern void probeTileShapeThreePoints(TObj *, int);

/* Turns the player with the left and right buttons. */
static __inline__ void dirA(TObj *o)
{
    unsigned short f = o->animFrame & 1;
    volatile unsigned short *k = &GV6.s70;
    unsigned short v;
    o->animFrame = f;
    if (*k & 0x2000) {
        o->animFrame = 0;
    } else {
        if (*k & 0x8000) v = 1; else v = f | 2;
        o->animFrame = v;
    }
}

/* Notes the up and down buttons in the direction. */
static __inline__ void dirF(TObj *o)
{
    volatile unsigned short *k = &GV6.s70;
    if (*k & 0x1000) o->animFrame |= 8;
    if (*k & 0x4000) o->animFrame |= 4;
}

/* Sets the direction in which the player aims, by the direction buttons. */
static __inline__ void dirC(TObj *o)
{
    volatile unsigned short *k = &GV6.s70;
    unsigned short f = o->animFrame & 1;
    o->animFrame = f;
    if (*k & 0x1000) {
        if (*k & 0x8000) o->animFrame = 5;
        else if (*k & 0x2000) o->animFrame = 4;
        else if (f) o->animFrame = 7;
        else o->animFrame = 6;
    } else {
        if (*k & 0x8000) o->animFrame = 3;
        else if (*k & 0x2000) o->animFrame = 2;
        else if (f) o->animFrame = 3;
        else o->animFrame = 2;
    }
}

/* Sets the direction in which the player aims, by the direction buttons. */
static __inline__ void dirD(TObj *o)
{
    volatile unsigned short *k = &GV6.s70;
    unsigned short f = o->animFrame & 1;
    o->animFrame = f;
    if (*k & 0x1000) {
        if (*k & 0x8000) o->animFrame = 5;
        else if (*k & 0x2000) o->animFrame = 4;
        else if (f) o->animFrame = 7;
        else o->animFrame = 6;
    } else {
        if (*k & 0x8000) o->animFrame = 1;
        else if (*k & 0x2000) o->animFrame = 0;
        else if (f) o->animFrame = 3;
        else o->animFrame = 2;
    }
}

/* Turns the player little by little to the slope of the ground. */
static __inline__ void turn(TObj *o)
{
    int a = o->d8c;
    unsigned int c = (unsigned char)(SLOPE_TILT_TABLE[o->wb0] - a);
    short s = c;
    unsigned short u = c;
    if (s != 0) {
        if (u < 0x80) {
            if (s >= 4) { o->d8c = a + 4; o->d8c = (*(unsigned char*)&o->d8c); }
            else if (s < 2) { o->d8c = a + 1; o->d8c = (*(unsigned char*)&o->d8c); }
            else { o->d8c = a + 2; o->d8c = (*(unsigned char*)&o->d8c); }
        } else {
            if (s < 0xfd) { o->d8c = a - 4; o->d8c = (*(unsigned char*)&o->d8c); }
            else if (s < 0xff) { o->d8c = a - 2; o->d8c = (*(unsigned char*)&o->d8c); }
            else { o->d8c = a - 1; o->d8c = (*(unsigned char*)&o->d8c); }
        }
    }
}

#define chk(o, n) \
    if ((*(unsigned char*)&o->wac) != 2 && o->step == n) { \
        if (o->b9e == 0) playerTryAttack(o, 1); \
    }

/* Runs the player's current step in normal play, and then the collisions. */
void func_800FFC74(TObj *o, int p2)
{
    short c;

    switch (o->step) {
    case 0:
        GAME_PLAYER_MODE[0] = 1;
        dirA(o);
        dirF(o);
        playerStepIdle(o);
        turn(o);
        playerCheckGroundAndFall(o);
        break;
    case 1:
        GAME_PLAYER_MODE[0] = 1;
        dirA(o);
        dirF(o);
        playerStepWalk(o);
        if (SPAD.s1fc & SPAD.s3c6) {
            o->b9c = 1;
            o->ba4 = 0;
            if ((GAME.area00_eventControl & 0x40) && (*(volatile unsigned short *)&GV6.s70 & SPAD.s3c4))
                o->ba7 = 1;
            o->step = 2;
            o->state = 0;
        }
        playerTryAttack(o, 0);
        turn(o);
        playerCheckGroundAndFall(o);
        break;
    case 2:
        dirA(o);
        playerStepJump(o);
        chk(o, 2);
        break;
    case 3:
        playerStepWeaponAttack(o);
        turn(o);
        playerCheckGroundAndFall(o);
        break;
    case 4:
        if (o->b9d == 0) {
            dirC(o);
            PLAYER_EXT[7] = o->animFrame;
        }
        playerStepAirWeaponAttack(o);
        turn(o);
        break;
    case 5:
        playerStepSpinOnObject(o);
        break;
    case 6:
        playerStepSwingFromObject(o);
        break;
    case 7:
        playerStepFlipOntoObject(o);
        break;
    case 8:
        playerStepClingToObject(o);
        break;
    case 9:
        playerStepSpinRelease(o);
        break;
    case 10:
        dirD(o);
        playerStepAttackJump(o);
        break;
    case 11:
        playerStepPerchLeap(o);
        break;
    case 12:
        playerStepFlipOntoPerch(o);
        break;
    case 13:
        playerStepClimb(o);
        break;
    case 14:
        playerStepBitten(o);
        break;
    case 15:
        playerStepBittenJump(o);
        break;
    case 16:
        playerStepSlopeSlide(o);
        break;
    case 17:
        playerStepLaneShiftFall(o);
        break;
    case 18:
        playerStepLaneJump(o);
        break;
    case 19:
        GAME_PLAYER_MODE[0] = 1;
        playerStepSkidStop(o);
        turn(o);
        break;
    case 0x15:
        playerStepRiseToCeiling(o);
        break;
    case 0x17:
        playerStepSlideDownSurface(o);
        break;
    case 0x18:
        playerStepClingWeaponAttack(o);
        turn(o);
        break;
    case 0x1b:
        playerStepSlideSteer(o);
        break;
    case 0x1c:
        GAME_PLAYER_MODE[0] = 1;
        dirA(o);
        dirF(o);
        playerStepPush(o);
        if (SPAD.s1fc & SPAD.s3c6) {
            o->b9c = 1;
            U8(o, 0xc3) = 0;
            o->step = 2;
            o->state = 0;
        }
        playerTryAttack(o, 0);
        turn(o);
        playerCheckGroundAndFall(o);
        break;
    case 0x1d:
        playerStepPerchIdle(o);
        break;
    case 0x1e:
        FUN_801237e4(o);
        break;
    case 0x1f:
        GAME_PLAYER_MODE[0] = 1;
        FUN_80121b58(o);
        playerTryAttack(o, 0);
        break;
    case 0x20:
        playerStepDepthShift(o);
        break;
    case 0x21:
        FUN_80121790(o);
        break;
    case 0x22:
        FUN_80122410(o);
        break;
    case 0x24:
        FUN_8011d7e0(o);
        break;
    case 0x25:
        FUN_8011e688(o);
        break;
    case 0x26:
        FUN_8011de64(o);
        break;
    case 0x27:
        FUN_8011e0d8(o);
        break;
    case 0x28:
        FUN_80121d6c(o);
        break;
    case 0x29:
        FUN_80122044(o);
        break;
    case 0x2a:
        playerStepItemReactionA(o);
        turn(o);
        playerCheckGroundAndFall(o);
        break;
    case 0x2b:
        playerStepItemReactionB(o);
        turn(o);
        playerCheckGroundAndFall(o);
        break;
    case 0x2e:
        playerStep2EByArea(o);
        break;
    case 0x23:
    case 0x2f:
        playerStepClimbObject(o);
        break;
    case 0x30:
        playerStepUseItem(o);
        break;
    case 0x31:
        playerStepWalkIntoDepth(o);
        break;
    case 0x32:
        playerStepRopeSwing(o);
        break;
    case 0x33:
        FUN_8011e358(o);
        break;
    case 0x34:
        FUN_8011e6b0(o);
        break;
    case 0x35:
        playerStepThrownOffBite(o);
        break;
    case 0x36:
        FUN_8011eae8(o);
        break;
    case 0x37:
        playerStepRopeJumpOff(o, p2);
        chk(o, 0x37);
        break;
    case 0x39:
        dirA(o);
        func_80101F30(o);
        chk(o, 0x39);
        break;
    case 0x3a:
        FUN_8011dc0c(o);
        break;
    case 0x3b:
        FUN_8011d9a4(o);
        break;
    case 0x3c:
        playerStep3CByArea(o);
        break;
    case 0x3d:
        GAME_PLAYER_MODE[0] = 1;
        playerStepSwim(o);
        break;
    case 0x3e:
        GAME_PLAYER_MODE[0] = 1;
        playerSwimDirFromPad(o);
        playerStepSwimUnderwater(o);
        break;
    case 0x3f:
        dirA(o);
        FUN_8011b330(o);
        break;
    case 0x40:
        playerStepGrabbedStruggle(o);
        break;
    case 0x41:
        dirD(o);
        FUN_8011b7d4(o);
        break;
    case 0x43:
        dirA(o);
        playerStepWaterJumpOut(o);
        chk(o, 0x43);
        break;
    case 0x44:
        playerStepSwimSpin(o);
        break;
    case 0x45:
        playerStepSuperJump(o);
        break;
    case 0x46:
        FUN_8011beac(o);
        break;
    case 0x47:
        FUN_8011b170(o);
        break;
    case 0x48:
        playerStep48ByArea(o);
        break;
    case 0x49:
    case 0x16:
        playerStepVerticalJump(o);
        break;
    case 0x63:
        switch (o->state) {
        case 0:
            o->timer = 0x3c;
            o->state++;
        case 1:
            if (--o->timer <= 0) {
                o->b04 = 1;
                o->step = 0;
                o->state = 0;
                o->substep = 0;
                o->active = 1;
                D_8009EE58 = 0;
                GVARS.playerLanded = 1;
            }
            break;
        }
        break;
    }
    c = 0;
    *(unsigned char *)&o->wa8 = 0;
    o->ba6 = 0;
    if (o->b9e == 0 && o->b04 == 5) {
        c = o->step == 0x40;
        if (o->step == 0x41) c++;
        if (o->step == 0x65) c++;
    }
    if (c == 0) objCollideSideWalls(o);
    if (SPAD.b1a4 == 0) playerHandleHazardContact(o, 1);
    probeTileShapeThreePoints(o, 4);
}
#elif defined(VERSION_BETA_980203)
// Beta version of PAL x000 80100788 (playerNormalModeDispatch.c): PAL C of src/playerNormalModeDispatch.c (playerNormalModeDispatch, twin score 0.903), edited (tools/jp_autofix.py edits) [-O2 -G0] (tools/demo_sweep.py)
#include "spad.h"
#include "gv6.h"
#include "gvars.h"
/* Player step dispatcher. turn(): the d8c store written in every leaf (cross-jumping shares only the store
   tail, as in the game); chk() is a macro so the step constant is loaded at the compare; dirC/dirD store
   animFrame per leaf (game reloads it afterwards). */
#include "TOBJ.H"
#include "raw7.h"
#include "gamestate.h"
extern unsigned char GAME_PLAYER_MODE[];  /* [0]: keeps the store before the animFrame accesses */
extern unsigned char *PLAYER_EXT;
extern unsigned char SLOPE_TILT_TABLE[];
extern void playerStepIdle(TObj *);
extern void playerStepWalk(TObj *);
extern void playerTryAttack(TObj *, int);
extern void playerStepJump(TObj *);
extern void playerStepWeaponAttack(TObj *);
extern void playerStepAirWeaponAttack(TObj *);
extern void playerStepSpinOnObject(TObj *);
extern void playerStepSwingFromObject(TObj *);
extern void playerStepFlipOntoObject(TObj *);
extern void playerStepClingToObject(TObj *);
extern void playerStepSpinRelease(TObj *);
extern void playerStepAttackJump(TObj *);
extern void playerStepPerchLeap(TObj *);
extern void playerStepFlipOntoPerch(TObj *);
extern void playerStepClimb(TObj *);
extern void playerStepBitten(TObj *);
extern void playerStepBittenJump(TObj *);
extern void playerStepSlopeSlide(TObj *);
extern void playerStepLaneShiftFall(TObj *);
extern void playerStepLaneJump(TObj *);
extern void playerStepSkidStop(TObj *);
extern void playerStepRiseToCeiling(TObj *);
extern void playerStepVerticalJump(TObj *);
extern void playerStepSlideDownSurface(TObj *);
extern void playerStepClingWeaponAttack(TObj *);
extern void playerStepSlideSteer(TObj *);
extern void playerStepPush(TObj *);
extern void playerStepPerchIdle(TObj *);
extern void FUN_801237e4(TObj *);
extern void FUN_80121b58(TObj *);
extern void playerStepDepthShift(TObj *);
extern void FUN_80121790(TObj *);
extern void FUN_80122410(TObj *);
extern void playerStepClimbObject(TObj *);
extern void FUN_8011d7e0(TObj *);
extern void FUN_8011e688(TObj *);
extern void FUN_8011de64(TObj *);
extern void FUN_8011e0d8(TObj *);
extern void FUN_80121d6c(TObj *);
extern void FUN_80122044(TObj *);
extern void playerStepItemReactionA(TObj *);
extern void playerStepItemReactionB(TObj *);
extern void playerCheckGroundAndFall(TObj *);
extern void playerStep2EByArea(TObj *);
extern void playerStepUseItem(TObj *);
extern void playerStepWalkIntoDepth(TObj *);
extern void playerStepRopeSwing(TObj *);
extern void FUN_8011e358(TObj *);
extern void FUN_8011e6b0(TObj *);
extern void playerStepThrownOffBite(TObj *);
extern void FUN_8011eae8(TObj *);
extern void playerStepRopeJumpOff(TObj *, int);
extern void FUN_8011dc0c(TObj *);
extern void FUN_8011d9a4(TObj *);
extern void playerStep3CByArea(TObj *);
extern void playerStepSwim(TObj *);
extern void playerSwimDirFromPad(TObj *);
extern void playerStepSwimUnderwater(TObj *);
extern void FUN_8011b330(TObj *);
extern void playerStepGrabbedStruggle(TObj *);
extern void FUN_8011b7d4(TObj *);
extern void playerStepWaterJumpOut(TObj *);
extern void playerStepSwimSpin(TObj *);
extern void playerStepSuperJump(TObj *);
extern void FUN_8011beac(TObj *);
extern void FUN_8011b170(TObj *);
extern void playerStep48ByArea(TObj *);
extern void objCollideSideWalls(TObj *);
extern void playerHandleHazardContact(TObj *, int);
extern void probeTileShapeThreePoints(TObj *, int);

/* Turns the player with the left and right buttons. */
static __inline__ void dirA(TObj *o)
{
    unsigned short f = o->animFrame & 1;
    volatile unsigned short *k = &GV6.s70;
    unsigned short v;
    o->animFrame = f;
    if (*k & 0x20) {
        o->animFrame = 0;
    } else {
        if (*k & 0x80) v = 1; else v = f | 2;
        o->animFrame = v;
    }
}

/* Notes the up and down buttons in the direction. */
static __inline__ void dirF(TObj *o)
{
    volatile unsigned short *k = &GV6.s70;
    if (*k & 0x10) o->animFrame |= 8;
    if (*k & 0x40) o->animFrame |= 4;
}

/* Sets the direction in which the player aims, by the direction buttons. */
static __inline__ void dirC(TObj *o)
{
    volatile unsigned short *k = &GV6.s70;
    unsigned short f = o->animFrame & 1;
    o->animFrame = f;
    if (*k & 0x10) {
        if (*k & 0x80) o->animFrame = 5;
        else if (*k & 0x20) o->animFrame = 4;
        else if (f) o->animFrame = 7;
        else o->animFrame = 6;
    } else {
        if (*k & 0x80) o->animFrame = 3;
        else if (*k & 0x20) o->animFrame = 2;
        else if (f) o->animFrame = 3;
        else o->animFrame = 2;
    }
}

/* Sets the direction in which the player aims, by the direction buttons. */
static __inline__ void dirD(TObj *o)
{
    volatile unsigned short *k = &GV6.s70;
    unsigned short f = o->animFrame & 1;
    o->animFrame = f;
    if (*k & 0x10) {
        if (*k & 0x80) o->animFrame = 5;
        else if (*k & 0x20) o->animFrame = 4;
        else if (f) o->animFrame = 7;
        else o->animFrame = 6;
    } else {
        if (*k & 0x80) o->animFrame = 1;
        else if (*k & 0x20) o->animFrame = 0;
        else if (f) o->animFrame = 3;
        else o->animFrame = 2;
    }
}

/* Turns the player little by little to the slope of the ground. */
static __inline__ void turn(TObj *o)
{
    int a = o->d8c;
    unsigned int c = (unsigned char)(SLOPE_TILT_TABLE[o->wb0] - a);
    short s = c;
    unsigned short u = c;
    if (s != 0) {
        if (u < 0x80) {
            if (s >= 4) { o->d8c = a + 4; o->d8c = (*(unsigned char*)&o->d8c); }
            else if (s < 2) { o->d8c = a + 1; o->d8c = (*(unsigned char*)&o->d8c); }
            else { o->d8c = a + 2; o->d8c = (*(unsigned char*)&o->d8c); }
        } else {
            if (s < 0xfd) { o->d8c = a - 4; o->d8c = (*(unsigned char*)&o->d8c); }
            else if (s < 0xff) { o->d8c = a - 2; o->d8c = (*(unsigned char*)&o->d8c); }
            else { o->d8c = a - 1; o->d8c = (*(unsigned char*)&o->d8c); }
        }
    }
}

#define chk(o, n) \
    if ((*(unsigned char*)&o->wac) != 2 && o->step == n) { \
        if (o->b9e == 0) playerTryAttack(o, 1); \
    }

/* Runs the player's current step in normal play, and then the collisions. */
void playerNormalModeDispatch(TObj *o, int p2)
{
    short c;

    switch (o->step) {
    case 0:
        GAME_PLAYER_MODE[0] = 1;
        dirA(o);
        dirF(o);
        playerStepIdle(o);
        turn(o);
        playerCheckGroundAndFall(o);
        break;
    case 1:
        GAME_PLAYER_MODE[0] = 1;
        dirA(o);
        dirF(o);
        playerStepWalk(o);
        if (SPAD.s1fc & SPAD.s3c6) {
            o->b9c = 1;
            o->ba4 = 0;
            U8(o, 0xcd) = 0;
            U8(o, 0xce) = 0;
            if ((GAME.area00_eventControl & 0x40) && (*(volatile unsigned short *)&GV6.s70 & SPAD.s3c4))
                o->ba7 = 1;
            o->step = 2;
            o->state = 0;
        }
        playerTryAttack(o, 0);
        turn(o);
        playerCheckGroundAndFall(o);
        break;
    case 2:
        dirA(o);
        playerStepJump(o);
        chk(o, 2);
        break;
    case 3:
        playerStepWeaponAttack(o);
        turn(o);
        if ((*(unsigned char*)&o->wac) < 2) playerCheckGroundAndFall(o);
        break;
    case 4:
        if (o->b9d == 0) {
            dirC(o);
            PLAYER_EXT[7] = o->animFrame;
        }
        playerStepAirWeaponAttack(o);
        turn(o);
        break;
    case 5:
        playerStepSpinOnObject(o);
        break;
    case 6:
        playerStepSwingFromObject(o);
        break;
    case 7:
        playerStepFlipOntoObject(o);
        break;
    case 8:
        playerStepClingToObject(o);
        break;
    case 9:
        playerStepSpinRelease(o);
        break;
    case 10:
        dirD(o);
        playerStepAttackJump(o);
        break;
    case 11:
        playerStepPerchLeap(o);
        break;
    case 12:
        playerStepFlipOntoPerch(o);
        break;
    case 13:
        playerStepClimb(o);
        break;
    case 14:
        playerStepBitten(o);
        break;
    case 15:
        playerStepBittenJump(o);
        break;
    case 16:
        playerStepSlopeSlide(o);
        break;
    case 17:
        playerStepLaneShiftFall(o);
        break;
    case 18:
        playerStepLaneJump(o);
        break;
    case 19:
        GAME_PLAYER_MODE[0] = 1;
        playerStepSkidStop(o);
        turn(o);
        break;
    case 0x15:
        playerStepRiseToCeiling(o);
        break;
    case 0x17:
        playerStepSlideDownSurface(o);
        break;
    case 0x18:
        playerStepClingWeaponAttack(o);
        turn(o);
        break;
    case 0x1b:
        playerStepSlideSteer(o);
        break;
    case 0x1c:
        GAME_PLAYER_MODE[0] = 1;
        dirA(o);
        dirF(o);
        playerStepPush(o);
        if (SPAD.s1fc & SPAD.s3c6) {
            o->b9c = 1;
            U8(o, 0xc3) = 0;
            o->step = 2;
            o->state = 0;
        }
        playerTryAttack(o, 0);
        turn(o);
        playerCheckGroundAndFall(o);
        break;
    case 0x1d:
        playerStepPerchIdle(o);
        break;
    case 0x1e:
        FUN_801237e4(o);
        break;
    case 0x1f:
        GAME_PLAYER_MODE[0] = 1;
        FUN_80121b58(o);
        playerTryAttack(o, 0);
        break;
    case 0x20:
        playerStepDepthShift(o);
        break;
    case 0x21:
        FUN_80121790(o);
        break;
    case 0x22:
        FUN_80122410(o);
        break;
    case 0x24:
        FUN_8011d7e0(o);
        break;
    case 0x25:
        FUN_8011e688(o);
        break;
    case 0x26:
        FUN_8011de64(o);
        break;
    case 0x27:
        FUN_8011e0d8(o);
        break;
    case 0x28:
        FUN_80121d6c(o);
        break;
    case 0x29:
        FUN_80122044(o);
        break;
    case 0x2a:
        playerStepItemReactionA(o);
        turn(o);
        playerCheckGroundAndFall(o);
        break;
    case 0x2b:
        playerStepItemReactionB(o);
        turn(o);
        playerCheckGroundAndFall(o);
        break;
    case 0x2e:
        playerStep2EByArea(o);
        break;
    case 0x23:
    case 0x2f:
        playerStepClimbObject(o);
        break;
    case 0x30:
        playerStepUseItem(o);
        break;
    case 0x31:
        playerStepWalkIntoDepth(o);
        break;
    case 0x32:
        playerStepRopeSwing(o);
        break;
    case 0x33:
        FUN_8011e358(o);
        break;
    case 0x34:
        FUN_8011e6b0(o);
        break;
    case 0x35:
        playerStepThrownOffBite(o);
        break;
    case 0x36:
        FUN_8011eae8(o);
        break;
    case 0x37:
        playerStepRopeJumpOff(o, p2);
        chk(o, 0x37);
        break;
    case 0x3a:
        FUN_8011dc0c(o);
        break;
    case 0x3b:
        FUN_8011d9a4(o);
        break;
    case 0x3c:
        playerStep3CByArea(o);
        break;
    case 0x3d:
        GAME_PLAYER_MODE[0] = 1;
        playerStepSwim(o);
        break;
    case 0x3e:
        GAME_PLAYER_MODE[0] = 1;
        playerSwimDirFromPad(o);
        playerStepSwimUnderwater(o);
        break;
    case 0x3f:
        dirA(o);
        FUN_8011b330(o);
        break;
    case 0x40:
        playerStepGrabbedStruggle(o);
        break;
    case 0x41:
        dirD(o);
        FUN_8011b7d4(o);
        break;
    case 0x43:
        dirA(o);
        playerStepWaterJumpOut(o);
        chk(o, 0x43);
        break;
    case 0x44:
        playerStepSwimSpin(o);
        break;
    case 0x45:
        playerStepSuperJump(o);
        break;
    case 0x46:
        FUN_8011beac(o);
        break;
    case 0x47:
        FUN_8011b170(o);
        break;
    case 0x48:
        playerStep48ByArea(o);
        break;
    case 0x49:
    case 0x16:
        playerStepVerticalJump(o);
        break;
    case 0x63:
        switch (o->state) {
        case 0:
            o->timer = 0x3c;
            o->state++;
        case 1:
            if (--o->timer <= 0) {
                o->b04 = 1;
                o->step = 0;
                o->state = 0;
                o->substep = 0;
                o->active = 1;
                GAME_PLAYER_MODE[0] = 0;
                GVARS.playerLanded = 1;
            }
            break;
        }
        break;
    }
    c = 0;
    *(unsigned char *)&o->wa8 = 0;
    o->ba6 = 0;
    if (o->b9e == 0 && o->b04 == 5) {
        c = o->step == 0x40;
        if (o->step == 0x41) c++;
        if (o->step == 0x65) c++;
    }
    if (c == 0) objCollideSideWalls(o);
    if (SPAD.b1a4 == 0) playerHandleHazardContact(o, 1);
    probeTileShapeThreePoints(o, 4);
}
#else
#include "spad.h"
#include "gv6.h"
#include "gvars.h"
/* Player step dispatcher. turn(): the d8c store written in every leaf (cross-jumping shares only the store
   tail, as in the game); chk() is a macro so the step constant is loaded at the compare; dirC/dirD store
   animFrame per leaf (game reloads it afterwards). */
#include "TOBJ.H"
#include "raw7.h"
#include "gamestate.h"
extern unsigned char GAME_PLAYER_MODE[];  /* [0]: keeps the store before the animFrame accesses */
extern unsigned char *PLAYER_EXT;
extern unsigned char SLOPE_TILT_TABLE[];
extern void playerStepIdle(TObj *);
extern void playerStepWalk(TObj *);
extern void playerTryAttack(TObj *, int);
extern void playerStepJump(TObj *);
extern void playerStepWeaponAttack(TObj *);
extern void playerStepAirWeaponAttack(TObj *);
extern void playerStepSpinOnObject(TObj *);
extern void playerStepSwingFromObject(TObj *);
extern void playerStepFlipOntoObject(TObj *);
extern void playerStepClingToObject(TObj *);
extern void playerStepSpinRelease(TObj *);
extern void playerStepAttackJump(TObj *);
extern void playerStepPerchLeap(TObj *);
extern void playerStepFlipOntoPerch(TObj *);
extern void playerStepClimb(TObj *);
extern void playerStepBitten(TObj *);
extern void playerStepBittenJump(TObj *);
extern void playerStepSlopeSlide(TObj *);
extern void playerStepLaneShiftFall(TObj *);
extern void playerStepLaneJump(TObj *);
extern void playerStepSkidStop(TObj *);
extern void playerStepRiseToCeiling(TObj *);
extern void playerStepVerticalJump(TObj *);
extern void playerStepSlideDownSurface(TObj *);
extern void playerStepClingWeaponAttack(TObj *);
extern void playerStepSlideSteer(TObj *);
extern void playerStepPush(TObj *);
extern void playerStepPerchIdle(TObj *);
extern void FUN_801237e4(TObj *);
extern void FUN_80121b58(TObj *);
extern void playerStepDepthShift(TObj *);
extern void FUN_80121790(TObj *);
extern void FUN_80122410(TObj *);
extern void playerStepClimbObject(TObj *);
extern void FUN_8011d7e0(TObj *);
extern void FUN_8011e688(TObj *);
extern void FUN_8011de64(TObj *);
extern void FUN_8011e0d8(TObj *);
extern void FUN_80121d6c(TObj *);
extern void FUN_80122044(TObj *);
extern void playerStepItemReactionA(TObj *);
extern void playerStepItemReactionB(TObj *);
extern void playerCheckGroundAndFall(TObj *);
extern void playerStep2EByArea(TObj *);
extern void playerStepUseItem(TObj *);
extern void playerStepWalkIntoDepth(TObj *);
extern void playerStepRopeSwing(TObj *);
extern void FUN_8011e358(TObj *);
extern void FUN_8011e6b0(TObj *);
extern void playerStepThrownOffBite(TObj *);
extern void FUN_8011eae8(TObj *);
extern void playerStepRopeJumpOff(TObj *, int);
extern void FUN_8011dc0c(TObj *);
extern void FUN_8011d9a4(TObj *);
extern void playerStep3CByArea(TObj *);
extern void playerStepSwim(TObj *);
extern void playerSwimDirFromPad(TObj *);
extern void playerStepSwimUnderwater(TObj *);
extern void FUN_8011b330(TObj *);
extern void playerStepGrabbedStruggle(TObj *);
extern void FUN_8011b7d4(TObj *);
extern void playerStepWaterJumpOut(TObj *);
extern void playerStepSwimSpin(TObj *);
extern void playerStepSuperJump(TObj *);
extern void FUN_8011beac(TObj *);
extern void FUN_8011b170(TObj *);
extern void playerStep48ByArea(TObj *);
extern void objCollideSideWalls(TObj *);
extern void playerHandleHazardContact(TObj *, int);
extern void probeTileShapeThreePoints(TObj *, int);

/* Turns the player with the left and right buttons. */
static __inline__ void dirA(TObj *o)
{
    unsigned short f = o->animFrame & 1;
    volatile unsigned short *k = &GV6.s70;
    unsigned short v;
    o->animFrame = f;
    if (*k & 0x20) {
        o->animFrame = 0;
    } else {
        if (*k & 0x80) v = 1; else v = f | 2;
        o->animFrame = v;
    }
}

/* Notes the up and down buttons in the direction. */
static __inline__ void dirF(TObj *o)
{
    volatile unsigned short *k = &GV6.s70;
    if (*k & 0x10) o->animFrame |= 8;
    if (*k & 0x40) o->animFrame |= 4;
}

/* Sets the direction in which the player aims, by the direction buttons. */
static __inline__ void dirC(TObj *o)
{
    volatile unsigned short *k = &GV6.s70;
    unsigned short f = o->animFrame & 1;
    o->animFrame = f;
    if (*k & 0x10) {
        if (*k & 0x80) o->animFrame = 5;
        else if (*k & 0x20) o->animFrame = 4;
        else if (f) o->animFrame = 7;
        else o->animFrame = 6;
    } else {
        if (*k & 0x80) o->animFrame = 3;
        else if (*k & 0x20) o->animFrame = 2;
        else if (f) o->animFrame = 3;
        else o->animFrame = 2;
    }
}

/* Sets the direction in which the player aims, by the direction buttons. */
static __inline__ void dirD(TObj *o)
{
    volatile unsigned short *k = &GV6.s70;
    unsigned short f = o->animFrame & 1;
    o->animFrame = f;
    if (*k & 0x10) {
        if (*k & 0x80) o->animFrame = 5;
        else if (*k & 0x20) o->animFrame = 4;
        else if (f) o->animFrame = 7;
        else o->animFrame = 6;
    } else {
        if (*k & 0x80) o->animFrame = 1;
        else if (*k & 0x20) o->animFrame = 0;
        else if (f) o->animFrame = 3;
        else o->animFrame = 2;
    }
}

/* Turns the player little by little to the slope of the ground. */
static __inline__ void turn(TObj *o)
{
    int a = o->d8c;
    unsigned int c = (unsigned char)(SLOPE_TILT_TABLE[o->wb0] - a);
    short s = c;
    unsigned short u = c;
    if (s != 0) {
        if (u < 0x80) {
            if (s >= 4) { o->d8c = a + 4; o->d8c = (*(unsigned char*)&o->d8c); }
            else if (s < 2) { o->d8c = a + 1; o->d8c = (*(unsigned char*)&o->d8c); }
            else { o->d8c = a + 2; o->d8c = (*(unsigned char*)&o->d8c); }
        } else {
            if (s < 0xfd) { o->d8c = a - 4; o->d8c = (*(unsigned char*)&o->d8c); }
            else if (s < 0xff) { o->d8c = a - 2; o->d8c = (*(unsigned char*)&o->d8c); }
            else { o->d8c = a - 1; o->d8c = (*(unsigned char*)&o->d8c); }
        }
    }
}

#define chk(o, n) \
    if ((*(unsigned char*)&o->wac) != 2 && o->step == n) { \
        if (o->b9e == 0) playerTryAttack(o, 1); \
    }

/* Runs the player's current step in normal play, and then the collisions. */
void playerNormalModeDispatch(TObj *o, int p2)
{
    short c;

    switch (o->step) {
    case 0:
        GAME_PLAYER_MODE[0] = 1;
        dirA(o);
        dirF(o);
        playerStepIdle(o);
        turn(o);
        playerCheckGroundAndFall(o);
        break;
    case 1:
        GAME_PLAYER_MODE[0] = 1;
        dirA(o);
        dirF(o);
        playerStepWalk(o);
        if (SPAD.s1fc & SPAD.s3c6) {
            GAME_PLAYER_MODE[0] = 0;
            o->b9c = 1;
            o->ba4 = 0;
            U8(o, 0xcd) = 0;
            U8(o, 0xce) = 0;
            if ((GAME.area00_eventControl & 0x40) && (*(volatile unsigned short *)&GV6.s70 & SPAD.s3c4))
                o->ba7 = 1;
            o->step = 2;
            o->state = 0;
        }
        playerTryAttack(o, 0);
        turn(o);
        playerCheckGroundAndFall(o);
        break;
    case 2:
        dirA(o);
        playerStepJump(o);
        chk(o, 2);
        break;
    case 3:
        playerStepWeaponAttack(o);
        turn(o);
        if ((*(unsigned char*)&o->wac) < 2) playerCheckGroundAndFall(o);
        break;
    case 4:
        if (o->b9d == 0) {
            dirC(o);
            PLAYER_EXT[7] = o->animFrame;
        }
        playerStepAirWeaponAttack(o);
        turn(o);
        break;
    case 5:
        playerStepSpinOnObject(o);
        break;
    case 6:
        playerStepSwingFromObject(o);
        break;
    case 7:
        playerStepFlipOntoObject(o);
        break;
    case 8:
        playerStepClingToObject(o);
        break;
    case 9:
        playerStepSpinRelease(o);
        break;
    case 10:
        dirD(o);
        playerStepAttackJump(o);
        break;
    case 11:
        playerStepPerchLeap(o);
        break;
    case 12:
        playerStepFlipOntoPerch(o);
        break;
    case 13:
        playerStepClimb(o);
        break;
    case 14:
        playerStepBitten(o);
        break;
    case 15:
        playerStepBittenJump(o);
        break;
    case 16:
        playerStepSlopeSlide(o);
        break;
    case 17:
        playerStepLaneShiftFall(o);
        break;
    case 18:
        playerStepLaneJump(o);
        break;
    case 19:
        GAME_PLAYER_MODE[0] = 1;
        playerStepSkidStop(o);
        turn(o);
        break;
    case 0x15:
        playerStepRiseToCeiling(o);
        break;
    case 0x17:
        playerStepSlideDownSurface(o);
        break;
    case 0x18:
        playerStepClingWeaponAttack(o);
        turn(o);
        break;
    case 0x1b:
        playerStepSlideSteer(o);
        break;
    case 0x1c:
        GAME_PLAYER_MODE[0] = 1;
        dirA(o);
        dirF(o);
        playerStepPush(o);
        if (SPAD.s1fc & SPAD.s3c6) {
            GAME_PLAYER_MODE[0] = 0;
            o->b9c = 1;
            U8(o, 0xc3) = 0;
            o->step = 2;
            o->state = 0;
        }
        playerTryAttack(o, 0);
        turn(o);
        playerCheckGroundAndFall(o);
        break;
    case 0x1d:
        playerStepPerchIdle(o);
        break;
    case 0x1e:
        FUN_801237e4(o);
        break;
    case 0x1f:
        GAME_PLAYER_MODE[0] = 1;
        FUN_80121b58(o);
        playerTryAttack(o, 0);
        break;
    case 0x20:
        playerStepDepthShift(o);
        break;
    case 0x21:
        FUN_80121790(o);
        break;
    case 0x22:
        FUN_80122410(o);
        break;
    case 0x24:
        FUN_8011d7e0(o);
        break;
    case 0x25:
        FUN_8011e688(o);
        break;
    case 0x26:
        FUN_8011de64(o);
        break;
    case 0x27:
        FUN_8011e0d8(o);
        break;
    case 0x28:
        FUN_80121d6c(o);
        break;
    case 0x29:
        FUN_80122044(o);
        break;
    case 0x2a:
        playerStepItemReactionA(o);
        turn(o);
        playerCheckGroundAndFall(o);
        break;
    case 0x2b:
        playerStepItemReactionB(o);
        turn(o);
        playerCheckGroundAndFall(o);
        break;
    case 0x2e:
        playerStep2EByArea(o);
        break;
    case 0x23:
    case 0x2f:
        playerStepClimbObject(o);
        break;
    case 0x30:
        playerStepUseItem(o);
        break;
    case 0x31:
        playerStepWalkIntoDepth(o);
        break;
    case 0x32:
        playerStepRopeSwing(o);
        break;
    case 0x33:
        FUN_8011e358(o);
        break;
    case 0x34:
        FUN_8011e6b0(o);
        break;
    case 0x35:
        playerStepThrownOffBite(o);
        break;
    case 0x36:
        FUN_8011eae8(o);
        break;
    case 0x37:
        playerStepRopeJumpOff(o, p2);
        chk(o, 0x37);
        break;
    case 0x3a:
        FUN_8011dc0c(o);
        break;
    case 0x3b:
        FUN_8011d9a4(o);
        break;
    case 0x3c:
        playerStep3CByArea(o);
        break;
    case 0x3d:
        GAME_PLAYER_MODE[0] = 1;
        playerStepSwim(o);
        break;
    case 0x3e:
        GAME_PLAYER_MODE[0] = 1;
        playerSwimDirFromPad(o);
        playerStepSwimUnderwater(o);
        break;
    case 0x3f:
        dirA(o);
        FUN_8011b330(o);
        break;
    case 0x40:
        playerStepGrabbedStruggle(o);
        break;
    case 0x41:
        dirD(o);
        FUN_8011b7d4(o);
        break;
    case 0x43:
        dirA(o);
        playerStepWaterJumpOut(o);
        chk(o, 0x43);
        break;
    case 0x44:
        playerStepSwimSpin(o);
        break;
    case 0x45:
        playerStepSuperJump(o);
        break;
    case 0x46:
        FUN_8011beac(o);
        break;
    case 0x47:
        FUN_8011b170(o);
        break;
    case 0x48:
        playerStep48ByArea(o);
        break;
    case 0x49:
    case 0x16:
        playerStepVerticalJump(o);
        break;
    case 0x63:
        switch (o->state) {
        case 0:
            o->timer = 0x3c;
            o->state++;
        case 1:
            if (--o->timer <= 0) {
                o->b04 = 1;
                o->step = 0;
                o->state = 0;
                o->substep = 0;
                o->active = 1;
                GAME_PLAYER_MODE[0] = 0;
                GVARS.playerLanded = 1;
            }
            break;
        }
        break;
    }
    c = 0;
    *(unsigned char *)&o->wa8 = 0;
    o->ba6 = 0;
    if (o->b9e == 0 && o->b04 == 5) {
        c = o->step == 0x40;
        if (o->step == 0x41) c++;
        if (o->step == 0x65) c++;
    }
    if (c == 0) objCollideSideWalls(o);
    if (SPAD.b1a4 == 0) playerHandleHazardContact(o, 1);
    probeTileShapeThreePoints(o, 4);
}
#endif
