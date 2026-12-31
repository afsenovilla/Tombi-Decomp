// FUNC 80104a04 724 X011
// MATCHING 80104a04 724
#include "spad.h"
#include "gv6.h"
#include "gvars.h"
#include "TOBJ.H"
#include "gamestate.h"
typedef struct { char p[8]; unsigned char b8; char q[0x20 - 9]; short w20; } G;
extern G *PLAYER_EXT;
extern int BITTEN_OBJECT;
extern int GRABBED_OBJECT;
extern int D_8009F0EC_r;
extern unsigned char SLOPE_TILT_TABLE[];
void setFacingFromPad(TObj *o);
void ObjMotionStep(TObj *o);
void ObjSetAnimFromTable(TObj *o);
void AnimJump(TObj *o, short n);
short ObjTileCollide(TObj *, int, int);
void playerSetFallLean(TObj *o);
int playerProbeGrab(TObj *o, int);
void playerEnterGrabStep(TObj *o, int);
void playerTryAttack(TObj *o, int);

/* Moves the player in the air with a bitten object: turn, bite again, grab or attack. */
void playerBittenJumpAirMove(TObj *o)
{
    o->h->raw += GVARS.driftH << 8;
    o->y.raw += ((short*)&GVARS.driftY)[0] << 8;
    setFacingFromPad(o);
    ObjMotionStep(o);
    if (*(unsigned char *)&o->wac == 2) {
        BITTEN_OBJECT = *(int *)((char *)o + 0xe4);
        PLAYER_EXT->b8 = 0;
        PLAYER_EXT->w20 = 0;
        o->d8c = 0;
        o->ba7 = 0;
        o->ba5 = 0;
        o->step = 0xe;
        o->state = 0;
        return;
    }
    if (o->b69 == 1) {
        ObjSetAnimFromTable(o);
        AnimJump(o, 0);
        PLAYER_EXT->b8 = 0;
        goto reset;
    }
    if (ObjTileCollide(o, 0, 0) != 0) {
        PLAYER_EXT->b8 = 0;
        o->d84 = 0;
        PLAYER_EXT->b8 = 0;
    reset:
        o->b9c = 0;
        o->ba7 = 0;
        o->wb2 = 0;
        o->velY = 0;
        *(unsigned char *)&o->wac = 0;
        o->d8c = SLOPE_TILT_TABLE[o->wb0];
        o->step = 0;
        o->state = 0;
        return;
    }
    if (o->animFrame & 1) {
        o->d8c += 0x10;
        if (o->d8c >= 0x300) {
            o->d8c = 0x300;
            PLAYER_EXT->b8 = 0;
            *((unsigned char *)o + 0xad) = 0;
            o->b9c = 2;
            o->wb2 = 0;
            PLAYER_EXT->w20 = 0xe;
            if ((((int*)&GAME.area00_eventControl)[0] & 0x40) && (*(volatile unsigned short *)&GV6.s70 & SPAD.s3c4))
                o->ba7 = 1;
            o->step = 2;
            o->state = 3;
            playerSetFallLean(o);
        }
    } else {
        o->d8c -= 0x10;
        if (o->d8c <= 0x100) {
            o->d8c = 0x100;
            PLAYER_EXT->b8 = 0;
            *((unsigned char *)o + 0xad) = 0;
            o->b9c = 2;
            o->wb2 = 0;
            PLAYER_EXT->w20 = 0xe;
            if ((((int*)&GAME.area00_eventControl)[0] & 0x40) && (*(volatile unsigned short *)&GV6.s70 & SPAD.s3c4))
                o->ba7 = 1;
            o->step = 2;
            o->state = 3;
            playerSetFallLean(o);
        }
    }
    if (*(unsigned char *)&o->wac < 2) {
        if ((GRABBED_OBJECT = playerProbeGrab(o, 0)) != 0) {
            PLAYER_EXT->b8 = 0;
            PLAYER_EXT->w20 = 0;
            *(unsigned char *)&o->wac = 0;
            o->ba7 = 0;
            o->b9c = 0;
            o->wb2 = 0;
            playerEnterGrabStep(o, D_8009F0EC_r == 1);
        }
    }
    if (o->step == 0xf && !o->b9e) playerTryAttack(o, 1);
}
