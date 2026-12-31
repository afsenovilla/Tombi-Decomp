// FUNC 80106b50 608 X013
// MATCHING 80106b50 608
#include "TOBJ.H"
#define B(o, n) (*((unsigned char *)(o) + (n)))
extern unsigned char *PLAYER_EXT;
extern unsigned char SLOPE_TILT_TABLE[];
extern void FUN_800eeb5c(TObj *, int); /* PlayerSetAnimIfChanged */
extern void FUN_8001e4f0(int); /* playSFX */
extern void playerSetAngleFromSlope(TObj *);
extern void playerSetFallLean(TObj *);
extern void playerStickToGround(TObj *);
extern void playerDecelerateSpeed(TObj *);
extern void playerMoveByAngleSpeed(TObj *);
extern void FUN_8001fec0(TObj *); /* AnimAdvance */

/* Player step: gesture after using item 0x82, in which the player slows down and may be hidden for a
 * moment. */
void playerStepItemReactionA(TObj *o)
{
    int t;
    unsigned char u;
    switch (o->state) {
    case 0:
        o->wb2 = 0;
        FUN_800eeb5c(o, 0x28);
        FUN_8001e4f0(0x20);
        if (B(o, 0xab) & 0x80) {
            o->active = 3;
            o->timer = 0x3c;
            o->state++;
        } else {
            o->timer = 0x28;
            o->state = 2;
        }
        break;
    case 1:
        playerSetAngleFromSlope(o);
        if (o->velY > 0x400) {
            B(o, 0xac) = 1;
            PLAYER_EXT[0x1e] = 0;
            PLAYER_EXT[0x1f] = 0;
            playerSetFallLean(o);
            o->step = 2;
            o->state = 3;
        }
        playerStickToGround(o);
        playerDecelerateSpeed(o);
        playerMoveByAngleSpeed(o);
        FUN_8001fec0(o);
        if (--o->timer <= 0) {
            o->active = 1;
            o->wb2 = 0;
            B(o, 0xac) = 0;
            B(o, 0xab) = 0;
            u = SLOPE_TILT_TABLE[o->wb0];
            o->b04 = 1;
            o->step = 0;
            o->state = 0;
            o->d8c = u;
            break;
        }
        break;
        {
            o->step = 0;
            o->state = 0;
            o->d8c = t;
        }
        break;
    case 2:
        B(o, 0xab) = 1;
        o->animFrame = (o->animFrame & 1) | 2;
        o->state++;
    case 3:
        playerSetAngleFromSlope(o);
        if (o->velY > 0x400) {
            B(o, 0xac) = 1;
            PLAYER_EXT[0x1e] = 0;
            PLAYER_EXT[0x1f] = 0;
            playerSetFallLean(o);
            o->step = 2;
            o->state = 3;
        }
        playerStickToGround(o);
        playerDecelerateSpeed(o);
        playerMoveByAngleSpeed(o);
        FUN_8001fec0(o);
        if (--o->timer <= 0) {
            t = SLOPE_TILT_TABLE[o->wb0];
            B(o, 0xab) = 0;
            o->b04 = 1;
            o->step = 0;
            o->state = 0;
            o->d8c = t;
        }
        break;
    }
}
