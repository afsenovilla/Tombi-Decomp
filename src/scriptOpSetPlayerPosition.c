// FUNC 80039db8 80 MAIN0
// MATCHING 80039db8 80
// Ported from psx_tomba (scriptop.c, scriptOpSetPlayerPosition); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "game.h"


/* Script opcode: moves the player to a position. */
void scriptOpSetPlayerPosition(void)
{
    PLAYER_H[1] = *(s32*)((u8*)SCRIPT_CTX + 0x1190);
    PLAYER_Y = *(s32*)((u8*)SCRIPT_CTX + 0x1194);
    PLAYER_D[1] = *(s32*)((u8*)SCRIPT_CTX + 0x1198);
    SCRIPT_CTX->pc++;
}
