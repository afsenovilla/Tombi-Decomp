// FUNC 8001d36c 324 MAIN0
// MATCHING 8001d36c 324
// Ported from psx_tomba (gamestate.c, updateMainObjects); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "game.h"

/* Updates the 200 common objects with the handler of their layer and type. */
void updateMainObjects(void)
{
    u8* s0 = (u8*)&OBJECT_POOL;
    u8* s1 = s0 + 2;

    *(s32*)&UPDATE_OBJECT_INDEX = 0;

    do {
        if (*s0 != 0) {
            switch (s1[0x1A] & 0x7F) {
            case 2:
                ((void (*)(u8*))D_800772BC[*s1])(s0);
                break;
            case 3:
                ((void (*)(u8*))D_8007C6B0[*s1])(s0);
                break;
            case 4:
                ((void (*)(u8*))D_8007D30C[*s1])(s0);
                break;
            case 5:
                ((void (*)(u8*))D_8007E8A8[*s1])(s0);
                break;
            }
        }
        s1 += 0xD4;
        s0 += 0xD4;
    } while (++(*(s32*)&UPDATE_OBJECT_INDEX) < 0xC8);
}
