// FUNC 801075d8 1576 X000
// MATCHING 801075d8 1576
// VERSION SLPS_01144 x00 801072B4 1512
#if defined(VERSION_SLPS_01144)
// VERSION SLPS_01144 x00 801072B4 1512
#if defined(VERSION_SLPS_01144)
#include "gv6.h"
#include "gvars.h"
#include "TOBJ.H"
#include "gamestate.h"
extern unsigned char *PLAYER_EXT;
extern char MOVE_TABLE_2[];
extern unsigned char GAME_PLAYER_MODE[];
extern unsigned short TICK_COUNT;
extern unsigned char SLOPE_TILT_TABLE[];
extern void playerSlopeSlideUpdateAnim(TObj *);
extern void playerSlopeSlideAccelerate(TObj *);
extern void playerMoveByAngleSpeed(TObj *);
extern void playerCheckGroundAndFall(TObj *);
extern void startPadVibration(int, int, int, int);
extern void spawnGroundDebris(int, int, int, int);
extern void applyFrameVelocityX(TObj *);
extern int AnimAdvance(TObj *);
extern void PlayerSetAnimIfChanged(TObj *, int);
extern short probeSidesAndApplyTileResponse(TObj *, int, int);

/* Step 0x10 of the player: tumbles down a slope at speed, until they stop, hit something or jump. */
void func_801072B4(TObj *o)
{
    unsigned char *g;
    unsigned char b;

    switch (o->state) {
    case 0:
        ((unsigned char *)o)[0xc7] = 1;
        o->b9d = 0;
        ((unsigned char *)o)[0xc6] = 0;
        ((unsigned char *)o)[0xd3] = 0;
        PLAYER_EXT[0] = 0;
        o->movetab = MOVE_TABLE_2;
        *(unsigned char *)&o->wac = 0;
        o->b6b = 0;
        o->ba4 = 0;
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        PLAYER_EXT[8] = o->bbe & 1;
        if (PLAYER_EXT[8] == 0) {
            if (o->wb2 < -0x144) o->wb2 = -0x144;
        } else {
            if (o->wb2 > 0x144) o->wb2 = 0x144;
        }
        o->state = 1;
        o->animFrame = o->bbe & 1;
    case 1:
        playerSlopeSlideUpdateAnim(o);
        playerSlopeSlideAccelerate(o);
        playerMoveByAngleSpeed(o);
        if (o->bbe == 0) {
            g = PLAYER_EXT;
            if (g[8] == o->animFrame) goto L;
            g[8] = 0;
            o->b9c = 0;
            o->d88 = 0;
            b = SLOPE_TILT_TABLE[o->wb0];
            o->ba4 = 0;
            o->step = 1;
            o->state = 0;
            o->d8c = b;
        } else if (o->ba6 >= 2) {
        L:
            o->b9c = 1;
            o->d88 = -0x100;
            o->ba4 = 0;
            if (o->ba6 & 6) {
                o->wb2 = 0;
                o->velH = 0;
                o->velV = 0;
                o->velX = 0;
                o->velY = 0;
            }
            o->state = 2;
        }
        playerCheckGroundAndFall(o);
        if (*(unsigned short *)0x1F8001FC & *(unsigned short *)0x1F8003C6) {
            if (o->wb2 > 0x200) o->wb2 = 0x200;
            if (o->wb2 < -0x200) o->wb2 = -0x200;
            o->ba4 = 0;
            o->b9c = 1;
            if (((int*)&GAME.area00_eventControl)[0] & 0x40) {
                if (*(volatile unsigned short *)&GV6.s70 & *(unsigned short *)0x1F8003C4) {
                    o->ba7 = 1;
                }
            }
            o->step = 2;
            o->state = 0;
        }
        if (*(unsigned short *)(PLAYER_EXT + 0x2c) < 4) {
            o->d8c = (-o->wb0 << 2) & 0xff;
        }
        if (o->ba4) {
            if ((TICK_COUNT & 0xf) == 0) spawnGroundDebris(o->h->p.whole, o->y.p.whole, o->d->p.whole, 0);
        }
        break;
    case 2:
        if (o->b6b + 0x20 < 0x100) o->b6b = o->b6b + 0x20; else o->b6b = 0xff;
        o->h->raw += ((short*)&GVARS.driftH)[0] << 8;
        o->y.raw += ((short*)&GVARS.driftY)[0] << 8;
        applyFrameVelocityX(o);
        AnimAdvance(o);
        o->d8c = (o->animFrame & 1) ? 0x100 - (o->b6b >> 2) : o->b6b >> 2;
        o->y.raw += o->d88 << 8;
        o->d88 += 0x20;
        if (o->d88 > 0) {
            o->timer = 4;
            o->state = 3;
        }
        break;
    case 3:
        if (--o->timer == 0) {
            o->b9c = 2;
            PlayerSetAnimIfChanged(o, 0x12);
            o->state++;
        }
        break;
    case 4:

        if (o->b6b - 0x20 < 0) o->b6b = 0; else o->b6b -= 0x20;
        applyFrameVelocityX(o);
        o->d8c = (o->animFrame & 1) ? 0x100 - (o->b6b >> 2) : o->b6b >> 2;
        o->y.raw += o->d88 << 8;
        o->d88 += 0x20;
        if (probeSidesAndApplyTileResponse(o, 0, 0)) {
            if (AnimAdvance(o)) {
                o->ba7 = 0;
                PLAYER_EXT[8] = 0;
                o->b9c = 0;
                o->d88 = 0;
                b = SLOPE_TILT_TABLE[o->wb0];
                o->ba4 = 0;
                o->d8c = b;
                if (((o->animFrame & 1) ? (*(volatile unsigned short *)&GV6.s70 & 0x8000) : (*(volatile unsigned short *)&GV6.s70 & 0x2000)) == 0) o->wb2 = 0;
                o->step = 0;
                o->state = 0;
            }
            if (*(unsigned short *)0x1F8001FC & *(unsigned short *)0x1F8003C6) {
                if (o->wb2 > 0x200) o->wb2 = 0x200;
                if (o->wb2 < -0x200) o->wb2 = -0x200;
                o->b9c = 1;
                o->ba4 = 0;
                if (((int*)&GAME.area00_eventControl)[0] & 0x40) {
                    if (*(volatile unsigned short *)&GV6.s70 & *(unsigned short *)0x1F8003C4) {
                        o->ba7 = 1;
                    }
                }
                o->step = 2;
                o->state = 0;
            }
        }
        break;
    }
}
#endif
#else
#include "gv6.h"
#include "gvars.h"
#include "TOBJ.H"
#include "gamestate.h"
extern unsigned char *PLAYER_EXT;
extern char MOVE_TABLE_2[];
extern unsigned char GAME_PLAYER_MODE[];
extern unsigned short TICK_COUNT;
extern unsigned char SLOPE_TILT_TABLE[];
extern void playerSlopeSlideUpdateAnim(TObj *);
extern void playerSlopeSlideAccelerate(TObj *);
extern void playerMoveByAngleSpeed(TObj *);
extern void playerCheckGroundAndFall(TObj *);
extern void startPadVibration(int, int, int, int);
extern void spawnGroundDebris(int, int, int, int);
extern void applyFrameVelocityX(TObj *);
extern int AnimAdvance(TObj *);
extern void PlayerSetAnimIfChanged(TObj *, int);
extern short probeSidesAndApplyTileResponse(TObj *, int, int);

/* Step 0x10 of the player: tumbles down a slope at speed, until they stop, hit something or jump. */
void playerStepSlopeSlide(TObj *o)
{
    unsigned char *g;
    unsigned char b;

    switch (o->state) {
    case 0:
        ((unsigned char *)o)[0xc7] = 1;
        o->b9d = 0;
        ((unsigned char *)o)[0xc6] = 0;
        ((unsigned char *)o)[0xe3] = 0;
        PLAYER_EXT[0] = 0;
        o->movetab = MOVE_TABLE_2;
        *(unsigned char *)&o->wac = 0;
        o->b6b = 0;
        o->ba4 = 0;
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        PLAYER_EXT[8] = o->bbe & 1;
        if (PLAYER_EXT[8] == 0) {
            if (o->wb2 < -0x144) o->wb2 = -0x144;
        } else {
            if (o->wb2 > 0x144) o->wb2 = 0x144;
        }
        o->state = 1;
        o->animFrame = o->bbe & 1;
    case 1:
        playerSlopeSlideUpdateAnim(o);
        playerSlopeSlideAccelerate(o);
        playerMoveByAngleSpeed(o);
        if (o->bbe == 0) {
            g = PLAYER_EXT;
            if (g[8] == o->animFrame) goto L;
            g[8] = 0;
            o->b9c = 0;
            o->d88 = 0;
            b = SLOPE_TILT_TABLE[o->wb0];
            o->ba4 = 0;
            o->step = 1;
            o->state = 0;
            o->d8c = b;
        } else if (o->ba6 >= 2) {
        L:
            o->b9c = 1;
            o->d88 = -0x100;
            o->ba4 = 0;
            if (o->ba6 & 6) {
                o->wb2 = 0;
                o->velH = 0;
                o->velV = 0;
                o->velX = 0;
                o->velY = 0;
            }
            o->step = 0x10;
            o->state = 2;
        }
        playerCheckGroundAndFall(o);
        if (*(unsigned short *)0x1F8001FC & *(unsigned short *)0x1F8003C6) {
            GAME_PLAYER_MODE[0] = 0;
            if (o->wb2 > 0x200) o->wb2 = 0x200;
            if (o->wb2 < -0x200) o->wb2 = -0x200;
            o->ba4 = 0;
            o->b9c = 1;
            if (((int*)&GAME.area00_eventControl)[0] & 0x40) {
                if (*(volatile unsigned short *)&GV6.s70 & *(unsigned short *)0x1F8003C4) {
                    o->ba7 = 1;
                }
            }
            o->step = 2;
            o->state = 0;
        }
        if (*(unsigned short *)(PLAYER_EXT + 0x2c) < 4) {
            o->d8c = (-o->wb0 << 2) & 0xff;
        }
        if (o->ba4) {
            if ((TICK_COUNT & 3) == 0) startPadVibration(0, 0, 0xff, 2);
            if ((TICK_COUNT & 0xf) == 0) spawnGroundDebris(o->h->p.whole, o->y.p.whole, o->d->p.whole, 0);
        }
        break;
    case 2:
        if (o->b6b + 0x20 < 0x100) o->b6b = o->b6b + 0x20; else o->b6b = 0xff;
        o->h->raw += ((short*)&GVARS.driftH)[0] << 8;
        o->y.raw += ((short*)&GVARS.driftY)[0] << 8;
        applyFrameVelocityX(o);
        AnimAdvance(o);
        o->d8c = (o->animFrame & 1) ? 0x100 - (o->b6b >> 2) : o->b6b >> 2;
        o->y.raw += o->d88 << 8;
        o->d88 += 0x20;
        if (o->d88 > 0) {
            o->timer = 4;
            o->state = 3;
        }
        break;
    case 3:
        if (--o->timer == 0) {
            o->b9c = 2;
            PlayerSetAnimIfChanged(o, 0x12);
            o->state++;
        }
        break;
    case 4:

        if (o->b6b - 0x20 < 0) o->b6b = 0; else o->b6b -= 0x20;
        applyFrameVelocityX(o);
        o->d8c = (o->animFrame & 1) ? 0x100 - (o->b6b >> 2) : o->b6b >> 2;
        o->y.raw += o->d88 << 8;
        o->d88 += 0x20;
        if (probeSidesAndApplyTileResponse(o, 0, 0)) {
            if (AnimAdvance(o)) {
                o->ba7 = 0;
                PLAYER_EXT[8] = 0;
                o->b9c = 0;
                o->d88 = 0;
                b = SLOPE_TILT_TABLE[o->wb0];
                o->ba4 = 0;
                o->d8c = b;
                if (((o->animFrame & 1) ? (*(volatile unsigned short *)&GV6.s70 & 0x80) : (*(volatile unsigned short *)&GV6.s70 & 0x20)) == 0) o->wb2 = 0;
                o->step = 0;
                o->state = 0;
            }
            if (*(unsigned short *)0x1F8001FC & *(unsigned short *)0x1F8003C6) {
                GAME_PLAYER_MODE[0] = 0;
                if (o->wb2 > 0x200) o->wb2 = 0x200;
                if (o->wb2 < -0x200) o->wb2 = -0x200;
                o->b9c = 1;
                o->ba4 = 0;
                if (((int*)&GAME.area00_eventControl)[0] & 0x40) {
                    if (*(volatile unsigned short *)&GV6.s70 & *(unsigned short *)0x1F8003C4) {
                        o->ba7 = 1;
                    }
                }
                o->step = 2;
                o->state = 0;
            }
        }
        break;
    }
}
#endif
