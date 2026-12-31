// FUNC 8010b444 832 X016
// MATCHING 8010b444 832
#include "gvars.h"
#include "TOBJ.H"

#define B(o, k) (*(unsigned char *)((char *)(o) + (k)))
#define G PLAYER_EXT
extern unsigned char *PLAYER_EXT;
extern char PLAYER_IDLE_ANIM[];
extern unsigned char SLOPE_TILT_TABLE[];
void playerSetJumpRiseVelocity(TObj *o);
void PlayerSetAnimIfChanged(TObj *o, int a);
void SfxPlay2(int a, int b);
void playerAirSpinToFall(TObj *o);
void AnimAdvance(TObj *o);
void ObjGravityStep(TObj *o);
void ObjAddVelY7E(TObj *o);
void TileCollideAt(TObj *o, short x, short y);
int ObjCheckHeadCollision(TObj *o);
short ObjTileCollide(TObj *o, int a, int b);
void AnimLoadDuration(TObj *o);

/* Forced step of the player: jumps without the pad and lands. */
void playerStepForcedJump(TObj *o)
{
    switch (o->state) {
    case 0:
        o->b69 = 0;
        B(o, 0x9e) = 0;
        o->b9c = 1;
        o->wb2 = 0;
        o->d8c = 0;
        o->wb0 = 0;
        o->wb6 = 0;
        G[8] = 0;
        *(short *)(G + 0x20) = 0;
        B(o, 0xac) = 0;
        playerSetJumpRiseVelocity(o);
        PlayerSetAnimIfChanged(o, 4);
        SfxPlay2(2, 4);
        o->state = 1;
    case 1:
        if (--G[9] != 0) {
            if (G[8] == 0) {
                (*(unsigned short *)(G + 0x20))++;
                playerSetJumpRiseVelocity(o);
            }
        } else {
            G[8] = 1;
            if (*(unsigned short *)(G + 0x20) >= 5) {
                G[8] = 0;
                o->state = 2;
            } else {
                (*(unsigned short *)(G + 0x20))++;
                playerSetJumpRiseVelocity(o);
            }
        }
    case 2:
        playerAirSpinToFall(o);
        AnimAdvance(o);
        o->h->raw += ((short*)&GVARS.driftH)[0] << 8;
        o->y.raw += ((short*)&GVARS.driftY)[0] << 8;
        o->h->raw += o->velX << 8;
        ObjGravityStep(o);
        ObjAddVelY7E(o);
        if (o->velY > 0) {
            o->b9c = 2;
            o->state = 3;
        }
        TileCollideAt(o, o->h->p.whole, o->y.p.whole + 0x10);
        if (ObjCheckHeadCollision(o)) {
            o->b9c = 2;
            o->velY = 0;
            *(short *)((char *)o + 0x82) = 0;
            o->state = 3;
        }
        o->b69 = 0;
        break;
    case 3:
        playerAirSpinToFall(o);
        AnimAdvance(o);
        B(o, 0x9e) = 0;
        o->wb0 = 0;
        o->wb6 = 0;
        o->h->raw += ((short*)&GVARS.driftH)[0] << 8;
        o->y.raw += ((short*)&GVARS.driftY)[0] << 8;
        o->h->raw += o->velX << 8;
        ObjGravityStep(o);
        ObjAddVelY7E(o);
        if (o->b69 == 1 || ObjTileCollide(o, 0, 0)) {
            G[8] = 0;
            B(o, 0xa5) = 0;
            o->b9c = 0;
            B(o, 0xac) = 0;
            o->wb2 = 0;
            o->velX = 0;
            o->velY = 0;
            *(short *)(G + 0x20) = 0;
            *(unsigned short *)(G + 0x2e) = 0xffff;
            *(short *)(G + 0x2c) = 0;
            o->anim = PLAYER_IDLE_ANIM;
            AnimLoadDuration(o);
            o->d8c = SLOPE_TILT_TABLE[o->wb0];
            o->state = 4;
        }
        break;
    case 4:
        break;
    }
}
