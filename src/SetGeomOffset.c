// FUNC 80063fdc 32 MAIN0
// MATCHING 80063fdc 32
// Ported from psx_tomba (psyq/libgte/reg12.c, SetGeomOffset); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"

/* Psy-Q libgte: sets the centre of the projection on screen. */
void SetGeomOffset(long ofx, long ofy) {
    __asm__ volatile("sll $4, %0, 16; sll $5, %1, 16; ctc2 $4, $24; ctc2 $5, $25" : : "r"(ofx), "r"(ofy));
}

__asm__("nop");
__asm__("nop");
