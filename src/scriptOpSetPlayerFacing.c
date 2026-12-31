// FUNC 8003aa3c 44 MAIN0
// MATCHING 8003aa3c 44
// Ported from psx_tomba (scriptop.c, scriptOpSetPlayerFacing); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "game.h"


/* Script opcode: turns the player. */
void scriptOpSetPlayerFacing(void)
{
    ScriptContext* q = SCRIPT_CTX;

    PLAYER_ANIM_FRAME = *(s32*)((u8*)q + 0x1190);
    asm("");
    q->pc++;
}
