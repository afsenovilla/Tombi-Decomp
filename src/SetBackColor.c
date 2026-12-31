// FUNC 80063f9c 32 MAIN0
// MATCHING 80063f9c 32
// HEADERS tomba24
// Ported from psx_tomba (../psyq/libgte/reg10.c, SetBackColor); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "psyq/libgte.h"
#include "psyq/inline_c.h"

/* Psy-Q libgte: sets the ambient colour. */
void SetBackColor(long rbk, long gbk, long bbk) {
    rbk <<= 4;
    gbk <<= 4;
    bbk <<= 4;
    gte_ldbkdir(rbk, gbk, bbk);
}
