// FUNC 800380bc 100 MAIN0
// MATCHING 800380bc 100
// Ported from psx_tomba (script.c, scriptReadOperand); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "game.h"


/* Reads an operand: a script variable (kind 0) or a 32-bit number. */
s32 scriptReadOperand(u8* src, u8 kind)
{
    ScriptContext* p = SCRIPT_CTX;
    u8  buf[4];
    u8* d;

    if (kind == 0) {
        return *(s32*)((u8*)p + src[0] * 4 + 0x1090);
    }
    d = buf;
    do {
        *d = *src;
        d++;
        src++;
    } while ((s32)d < (s32)&buf[4]);
    return *(s32*)buf;
}
