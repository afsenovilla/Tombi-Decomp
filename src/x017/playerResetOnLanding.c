// FUNC 800ef388 216 X017
// MATCHING 800ef388 216
#include "TOBJ.H"
extern void SfxPlay3(int a, int b);
extern short probeSidesAndApplyTileResponse(TObj *o, int a, int b);
extern unsigned char *PLAYER_EXT;
extern unsigned char *GRABBED_OBJECT;

/* Returns the player to standing after landing. No caller found. */
void playerResetOnLanding(TObj *o)
{
    if (o->b69 != 0) {
        SfxPlay3(0x1c, 0x7f);
        PLAYER_EXT[8] = 0;
        o->ba7 = 0;
        *(char *)&o->wac = 0;
        o->b9c = 0;
        o->b9e = 0;
        *(char *)&o->waa = 0;
        o->step = 0;
        o->state = 0;
    }
    if (GRABBED_OBJECT != 0 && GRABBED_OBJECT[2] == 0x14 && probeSidesAndApplyTileResponse(o, 0, 0) != 0) {
        SfxPlay3(0x1c, 0x7f);
        PLAYER_EXT[8] = 0;
        o->ba7 = 0;
        *(char *)&o->wac = 0;
        o->b9c = 0;
        o->b9e = 0;
        *(char *)&o->waa = 0;
        o->step = 0;
        o->state = 0;
    }
}
