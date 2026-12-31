// FUNC 8010eaf8 1532 X019
// MATCHING 8010eaf8 1532
#include "gv2.h"
#include "gcd.h"
#include "gv6.h"
#include "TOBJ.H"
#include "raw7.h"
#include "gamestate.h"

typedef struct { short f0, f2, f4, f6, f8; short pad[5]; } T8010EAF8;

extern T8010EAF8 PLAYER_MOVE_PARAMS[];

/* Gets the index of the speed table, by the surface and the state of the player. */
static __inline__ int getU(TObj *o)
{
    int b = U8(o, 0xc1);
    int u = GV2.bb3 + b * 4;
    if ((GAME.displayExpBar & 3) != 0)
        u = (unsigned char)b << 2 | 3;
    if (GCD.bcf06 != 0)
        u = 8;
    if (GCD.bd006 != 0)
        u = 8;
    return u;
}

/* Lowers a value towards zero step by step. */
static __inline__ void decel(TObj *o, int u)
{
    unsigned short x = o->velX;
    int xs;
    int r;
    if ((unsigned short)(x + PLAYER_MOVE_PARAMS[u].f6) <= PLAYER_MOVE_PARAMS[u].f6 * 2) {
        o->velX = 0;
        return;
    }
    if (o->animFrame & 1) {
        xs = (short)x;
        if (xs < 0)
            r = xs + PLAYER_MOVE_PARAMS[U8(o, 0xc1)].f6;
        else
            r = xs - PLAYER_MOVE_PARAMS[u].f8;
    } else {
        xs = (short)x;
        if (xs > 0)
            r = xs - PLAYER_MOVE_PARAMS[U8(o, 0xc1)].f6;
        else
            r = xs + PLAYER_MOVE_PARAMS[u].f8;
    }
    o->velX = r;
}

/* Horizontal control of the player in the air: speeds up towards the held direction, or slows down. */
void playerAirAccelerateX(TObj *o)
{
    short u = getU(o);
    unsigned short acc = PLAYER_MOVE_PARAMS[u].f4;
    unsigned short lim = PLAYER_MOVE_PARAMS[u].f0;
    unsigned short max = PLAYER_MOVE_PARAMS[u].f2;
    unsigned char b;

    if (GV6.s10 == 7) {
        if (o->velY > 0) {
            switch (o->animFrame) {
            case 0:
            case 4:
                b = o->ba6;
                if (b & 2)
                    if (!(b & 1))
                        return;
                if (o->velX >= (short)lim)
                    o->velX = o->velX - acc;
                else
                    o->velX = o->velX + acc;
                break;
            case 1:
            case 5:
                b = o->ba6;
                if (b & 2)
                    if (b & 1)
                        return;
                if (o->velX <= -(short)lim)
                    o->velX = o->velX + acc;
                else
                    o->velX = o->velX - acc;
                break;
            default:
                decel(o, u);
                break;
            }
        } else {
            switch (o->animFrame) {
            case 0:
            case 4:
                b = o->ba6;
                if (b & 2)
                    if (!(b & 1))
                        return;
                o->velX += acc;
                if (o->velX > (short)max)
                    o->velX = max;
                break;
            case 1:
            case 5:
                b = o->ba6;
                if (b & 2)
                    if (b & 1)
                        return;
                o->velX -= acc;
                if (o->velX < -(short)max)
                    o->velX = -max;
                break;
            default:
                decel(o, u);
                break;
            }
        }
    } else {
        if (o->velY > 0) {
            switch (o->animFrame) {
            case 0:
            case 4:
                b = o->ba6;
                if (b & 2)
                    if (!(b & 1))
                        return;
                if (o->velX >= (short)lim)
                    o->velX = o->velX - acc;
                else
                    o->velX = o->velX + acc;
                break;
            case 1:
            case 5:
                b = o->ba6;
                if (b & 2)
                    if (b & 1)
                        return;
                if (o->velX <= -(short)lim)
                    o->velX = o->velX + acc;
                else
                    o->velX = o->velX - acc;
                break;
            default:
                decel(o, u);
                break;
            }
        } else {
            switch (o->animFrame) {
            case 0:
            case 4:
                b = o->ba6;
                if (b & 2)
                    if (!(b & 1))
                        return;
                o->velX += acc;
                if (o->velX > (short)max)
                    o->velX = max;
                break;
            case 1:
            case 5:
                b = o->ba6;
                if (b & 2)
                    if (b & 1)
                        return;
                o->velX -= acc;
                if (o->velX < -(short)max)
                    o->velX = -max;
                break;
            default:
                decel(o, u);
                break;
            }
        }
    }
}
