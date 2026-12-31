// FUNC 8003af94 32 MAIN0
// MATCHING 8003af94 32
// Ported from psx_tomba (scriptop.c, opNop); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "game.h"


/* Scene script opcode that does nothing. */
void opNop(void)
{
    SCRIPT_CTX->pc++;
}
