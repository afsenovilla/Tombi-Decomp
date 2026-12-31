// VERSION SLPM_80165 slpm80165 80051D18 48
#if defined(VERSION_SLPM_80165)
// Demo version of PAL main0 8005C800 (tolower.c): toupper, the twin of PAL tolower.
// Ported from psx_tomba (psyq/libc2/ctype.c, tolower); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "psyq/ctype.h"


/* C library: converts a letter to upper case. */
char toupper(char c)
{
    if (islower(c)) {
        c = _toupper(c);
    }
    return c;
}
#endif
