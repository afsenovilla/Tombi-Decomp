// FUNC 80108dbc 420 X019
// MATCHING 80108dbc 420
#include "TOBJ.H"
#include "raw7.h"
extern TObj *PLAYER_EXT;
extern unsigned char GVARS_PLAYER_LANDED;
extern unsigned short SPAWN_AXIS_SWAP;
extern unsigned char SLOPE_TILT_TABLE[];
extern void PlayerSetAnimIfChanged(TObj *, int);
extern void FUN_8001fec0(TObj *); /* AnimAdvance */

/* Event step of the player: walks into the depth of the scene, as through a door. */
void playerEventStepWalkIntoDepth(TObj *o)
{
    switch (o->state) {
    case 0:
        (*(unsigned char*)&PLAYER_EXT->w08) = o->active;
        (*(unsigned char*)((char*)&PLAYER_EXT->w08 + 1)) = 0;
        o->velX = 0x5a;
        o->active = 3;
        (*(unsigned char*)((char*)&o->da0 + 3)) = 2;
        o->d8c = 0;
        o->velY = 0;
        o->b9c = 0;
        o->b9d = 0;
        o->b9e = 0;
        o->b9f = 0;
        (*(unsigned char*)((char*)&o->wac + 1)) = 0;
        o->b69 = 0;
        o->state++;
        o->animFrame &= 1;
        PlayerSetAnimIfChanged(o, 0x2c);
    case 1:
        FUN_8001fec0(o);
        if (SPAWN_AXIS_SWAP & 1)
            o->d->p.whole += 2;
        else
            o->d->p.whole -= 2;
        if ((o->velX -= 2) == 0)
            o->state = 9;
        break;
    case 9:
        GVARS_PLAYER_LANDED = 1;
        (*(signed char*)&o->b0f) = -8;
        o->ba5 = 0;
        o->b9c = 0;
        (*(unsigned char*)&o->wac) = 0;
        o->wb2 = 0;
        o->velX = 0;
        o->velY = 0;
        PLAYER_EXT->timer = 0;
        o->active = 1;
        o->d8c = SLOPE_TILT_TABLE[o->wb0];
        o->b04 = 1;
        o->step = 0;
        o->state = 0;
        break;
    }
}
