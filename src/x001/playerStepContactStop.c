// FUNC 80121b58 532 X001
// MATCHING 80121b58 532
// VERSION SLPS_01144 x01 80120A8C 504
#if defined(VERSION_SLPS_01144)
#include "gv2.h"
#include "TOBJ.H"
extern TObj *PLAYER_EXT;
extern unsigned short PAD_PRESSED;
extern int GAME_AREA00_EVENT_CONTROL[];
extern unsigned short JOYPAD_STATE, BUTTON_MASK_A, BUTTON_MASK_B;
extern char PLAYER_IDLE_ANIM[];
extern void FUN_8001e4f0(int);
extern void startPadVibration(int, int, int, int);
extern void spawnGroundDebris(int, short, int, int);
extern void playerApplySpeedFriction(TObj *);
extern void playerMoveByAngleSpeed(TObj *);
extern void playerCheckGroundAndFall(TObj *);
extern void playerContactStopCheckJump(TObj *);
extern void setFacingAndUpDownFromPad(TObj *);
extern void AnimLoadDuration(TObj *);

/* Player step: slides to a stop on the ground, with dust and vibration. */
void func_80120A8C(TObj *o)
{
    *(char *)&o->wac = 0;
    switch (o->state) {
    case 0:
        FUN_8001e4f0(0x3e);
        spawnGroundDebris(o->h->p.whole, o->y.p.whole, o->d->p.whole, 0);
        o->state++;
    case 1:
        o->d8c = 0;
        o->velX = 0;
        o->velY = 0;
        o->wb6 = 0;
        o->state++;
    case 2:
        playerApplySpeedFriction(o);
        playerMoveByAngleSpeed(o);
        playerCheckGroundAndFall(o);
        playerContactStopCheckJump(o);
        if (o->wb2 == 0) {
            o->state = 3;
        }
        break;
    case 3:
        PLAYER_EXT->animFrame = 0xffff;
        PLAYER_EXT->animTimer = 0;
        o->anim = PLAYER_IDLE_ANIM;
        AnimLoadDuration(o);
        o->wb2 = 0;
        o->ba4 = 0;
        o->b9e = 0;
        o->velX = 0;
        o->velY = 0;
        o->velH = 0;
        o->velV = 0;
        o->state++;
    case 4:
        setFacingAndUpDownFromPad(o);
        if (JOYPAD_STATE & 0xa000) {
            FUN_8001e4f0(0x3e);
        }
        if (JOYPAD_STATE & BUTTON_MASK_B) {
            FUN_8001e4f0(0x3e);
            spawnGroundDebris(o->h->p.whole, o->y.p.whole, o->d->p.whole, 0);
            o->b9c = 1;
            o->b04 = 1;
            o->y.p.whole -= 8;
            if ((GAME_AREA00_EVENT_CONTROL[0] & 0x40) && (*(volatile unsigned short *)&PAD_PRESSED & BUTTON_MASK_A)) {
                o->ba7 = 1;
            }
            o->step = 2;
            o->state = 0;
        }
        break;
    }
}
#else
#include "gv2.h"
#include "TOBJ.H"
extern TObj *PLAYER_EXT;
extern unsigned short PAD_PRESSED;
extern int GAME_AREA00_EVENT_CONTROL[];
extern unsigned short JOYPAD_STATE, BUTTON_MASK_A, BUTTON_MASK_B;
extern char PLAYER_IDLE_ANIM[];
extern void FUN_8001e4f0(int);
extern void startPadVibration(int, int, int, int);
extern void spawnGroundDebris(int, short, int, int);
extern void playerApplySpeedFriction(TObj *);
extern void playerMoveByAngleSpeed(TObj *);
extern void playerCheckGroundAndFall(TObj *);
extern void playerContactStopCheckJump(TObj *);
extern void setFacingAndUpDownFromPad(TObj *);
extern void AnimLoadDuration(TObj *);

/* Player step: slides to a stop on the ground, with dust and vibration. */
void playerStepContactStop(TObj *o)
{
    *(char *)&o->wac = 0;
    switch (o->state) {
    case 0:
        FUN_8001e4f0(0x3e);
        startPadVibration(0, 0, 0xff, 0x14);
        spawnGroundDebris(o->h->p.whole, o->y.p.whole, o->d->p.whole, 0);
        o->state++;
    case 1:
        o->d8c = 0;
        o->velX = 0;
        o->velY = 0;
        o->wb6 = 0;
        o->state++;
    case 2:
        playerApplySpeedFriction(o);
        playerMoveByAngleSpeed(o);
        playerCheckGroundAndFall(o);
        playerContactStopCheckJump(o);
        if (o->wb2 == 0) {
            o->state = 3;
        }
        break;
    case 3:
        PLAYER_EXT->animFrame = 0xffff;
        PLAYER_EXT->animTimer = 0;
        o->anim = PLAYER_IDLE_ANIM;
        AnimLoadDuration(o);
        o->wb2 = 0;
        o->ba4 = 0;
        o->b9e = 0;
        o->velX = 0;
        o->velY = 0;
        o->velH = 0;
        o->velV = 0;
        o->state++;
    case 4:
        setFacingAndUpDownFromPad(o);
        if (JOYPAD_STATE & 0xa0) {
            FUN_8001e4f0(0x3e);
        }
        if (JOYPAD_STATE & BUTTON_MASK_B) {
            GV2.bb0 = 0;
            FUN_8001e4f0(0x3e);
            spawnGroundDebris(o->h->p.whole, o->y.p.whole, o->d->p.whole, 0);
            o->b9c = 1;
            o->b04 = 1;
            o->y.p.whole -= 8;
            if ((GAME_AREA00_EVENT_CONTROL[0] & 0x40) && (*(volatile unsigned short *)&PAD_PRESSED & BUTTON_MASK_A)) {
                o->ba7 = 1;
            }
            o->step = 2;
            o->state = 0;
        }
        break;
    }
}
#endif
