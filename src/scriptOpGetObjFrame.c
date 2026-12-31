// FUNC 8003a328 80 MAIN0
// MATCHING 8003a328 80
// Ported from psx_tomba (scriptop.c, scriptOpGetObjFrame); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "game.h"


/* Script opcode: returns the facing / frame of an object. */
void scriptOpGetObjFrame(void)
{
    ScriptContext* p = SCRIPT_CTX;
    u8* obj = SCRIPT_OBJECTS[*(s32*)((u8*)p + 0x1190)];

    if (obj != NULL) {
        *(s32*)((u8*)p + 0x1190) = *(u16*)(obj + 0x2E);
    }
    p->pc++;
}
