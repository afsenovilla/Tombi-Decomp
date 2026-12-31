// FUNC 8010f328 216 X001
// MATCHING 8010f328 216
#include "TOBJ.H"
extern unsigned char GAME_EQUIPPED_PANTS;
extern unsigned char DAT_8009c990;
extern unsigned char DAT_8009cf06;
extern unsigned char DAT_8009d006;
extern TObj *PLAYER_EXT;
extern unsigned short PLAYER_MOVE_PARAMS_JUMP_RISE_VEL[][10];

/* Sets the speed of the jump by how long the button has been held, the outfit and the floor. */
void playerSetJumpRiseVelocity(TObj *o)
{
    int b = ((unsigned char *)o)[0xc1];
    int u = GAME_EQUIPPED_PANTS + b * 4;
    if ((DAT_8009c990 & 3) != 0)
        u = (unsigned char)b << 2 | 3;
    if (DAT_8009cf06 != 0)
        u = 8;
    if (DAT_8009d006 != 0)
        u = 8;
    switch ((unsigned short)PLAYER_EXT->timer) {
    case 0 ... 12:
        o->velY = PLAYER_MOVE_PARAMS_JUMP_RISE_VEL[u][2];
        break;
    case 13:
        o->velY = PLAYER_MOVE_PARAMS_JUMP_RISE_VEL[u][1];
        break;
    }
}
