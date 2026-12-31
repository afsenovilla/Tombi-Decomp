// FUNC 801185e4 656 X017
// MATCHING 801185e4 656
#include "gcd.h"
#include "gvars.h"
#include "TOBJ.H"
#include "gamestate.h"
#include "camera.h"

extern TObj PLAYER;
extern unsigned char D_800A60E0, D_8009C939, GVARS_PLAYER_LANDED;
extern unsigned char PLAYER_STATE[], PLAYER_SUBSTATE[], PLAYER_STEP[], TALK_POSE[], D_8009C939A[];
extern short VIEW_CAMERA_X[], VIEW_CAMERA_Y[];
extern void FUN_8001e5f4(int, int); /* SfxPlay3 */
extern unsigned int FUN_8001f9e0(void); /* Rand */
extern void playerSetAnim(TObj *, int, int);
extern void FUN_800eeb5c(TObj *, int); /* PlayerSetAnimIfChanged */

/* Scene of the entrance: the player comes in from the background and stops to look. */
void a17EntranceEventStep(TObj *o)
{
    short *s;
    int k;

    switch (o->state) {
    case 0:
        if (GAME.selectedSpawnPoint == 0) {
            D_800A60E0 = 8;
            break;
        }
        if (PLAYER.d->p.whole >= 100)
            break;
        o->state = 2;
        if (GCD.bcfd6 == 0)
            break;
        if (GCD.bd007 != 0)
            break;
        PLAYER_STATE[0] = 5;
        PLAYER_SUBSTATE[0] = 100;
        PLAYER_STEP[0] = 0;
        TALK_POSE[0] = 2;
        o->w08 = 30;
        o->a.raw = VIEW_CAMERA_X[0];
        o->y.raw = VIEW_CAMERA_Y[0];
        D_8009C939A[0] = 1;
        FUN_8001e5f4(0x28, 0x7f);
        o->state = 3;
        GCD.bd007 = 1;
        GVARS.b3f = 1;
        GVARS.b42 = 1;
        break;
    case 1:
    case 2:
        D_800A60E0 = 8;
        break;
    case 3:
        s = &VIEW_CAMERA.pos[0].p.hi;
        k = 4;
        *s = o->a.raw - k + (int)(FUN_8001f9e0() & 7);
        k = 2;
        VIEW_CAMERA_Y[0] = o->y.raw - k + (int)(FUN_8001f9e0() & 3);
        if (--o->w08 > 0)
            break;
        TALK_POSE[0] = 0;
        *s = o->a.raw;
        GVARS_PLAYER_LANDED = 1;
        D_8009C939 = 0;
        VIEW_CAMERA.pos[1].p.hi = o->y.raw;
        o->state = 4;
        *(short *)((char *)o + 8) = 60; /* raw store keeps it after the state store */
        break;
    case 4:
        if (--o->w08 > 0)
            break;
        playerSetAnim(&PLAYER, 0x24, 0);
        o->w08 = 60;
        o->state++;
        break;
    case 5:
        if (--o->w08 > 0)
            break;
        FUN_800eeb5c(&PLAYER, 0x2b);
        o->state++;
        break;
    case 6:
        PLAYER.d->p.whole += 3;
        break;
    }
}
