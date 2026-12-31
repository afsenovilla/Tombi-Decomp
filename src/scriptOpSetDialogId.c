// FUNC 8003aabc 44 MAIN0
// MATCHING 8003aabc 44
// Ported from psx_tomba (scriptop.c, scriptOpSetDialogId); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "game.h"


/* Script opcode: stores the dialogue number to use (D_8009BCAA). */
void scriptOpSetDialogId(void)
{
    ScriptContext* q = SCRIPT_CTX;

    D_8009BCAA = *(s32*)((u8*)q + 0x1190);
    asm("");
    q->pc++;
}
