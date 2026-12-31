// FUNC 8010f0f4 352 X001
// MATCHING 8010f0f4 352
#include "gcd.h"
#include "gv2.h"
#include "gamestate.h"
typedef struct T { short lim; unsigned short inc; char pad[16]; } T;
typedef struct O {
    char p0[0x7e]; short w7e;
    char p1[0xb2 - 0x80]; short wb2;
    char p2[0xc1 - 0xb4]; unsigned char bc1;
} O;
typedef struct G { char p0[0x20]; unsigned short w20; } G;
extern G *PLAYER_EXT;
extern T PLAYER_MOVE_PARAMS_GRAVITY[];

/* Gets the index of the speed table, by the surface and the state of the player. */
static __inline__ int getk(O *o)
{
    int b = o->bc1;
    int u = GV2.bb3 + b * 4;
    if ((GAME.displayExpBar & 3) != 0)
        u = (unsigned char)b << 2 | 3;
    if (GCD.bcf06 != 0)
        u = 8;
    if (GCD.bd006 != 0)
        u = 8;
    return u;
}

/* Applies the player's gravity: adds it to the vertical speed, limited by the values of the current outfit
 * and move. */
void ObjGravityStep(O *o)
{
    short a; short k;
    a = o->wb2 < 0 ? -o->wb2 : o->wb2;
    k = getk(o);
    switch (PLAYER_EXT->w20) {
    case 0 ... 12:
        o->w7e += PLAYER_MOVE_PARAMS_GRAVITY[k].inc;
        break;
    default:
        o->w7e += PLAYER_MOVE_PARAMS_GRAVITY[k].inc - (a >> 7) - 8;
        break;
    }
    if (PLAYER_MOVE_PARAMS_GRAVITY[k].lim < o->w7e)
        o->w7e = PLAYER_MOVE_PARAMS_GRAVITY[k].lim;
    if (o->w7e < -PLAYER_MOVE_PARAMS_GRAVITY[k].lim)
        o->w7e = -PLAYER_MOVE_PARAMS_GRAVITY[k].lim;
}
