// FUNC 800635e8 100 MAIN0
// MATCHING 800635e8 100
// Ported from psx_tomba (psyq/libgte/fog_01.c, SetFogNear); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"

/* Psy-Q libgte: sets the distance where the fog begins. */
void SetFogNear(long a, long h) {
    SetDQA(-(a * 0x140) / h);
    SetDQB(0x01400000);
}
