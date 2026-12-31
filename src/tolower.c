// FUNC 8005c800 48 MAIN0
// MATCHING 8005c800 48
// Ported from psx_tomba (psyq/libc2/ctype.c, tolower); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "psyq/ctype.h"

char toupper(char c);

/* C library: converts a letter to lower case. */
char tolower(char c)
{
    if (isupper(c)) {
        c = _tolower(c);
    }
    return c;
}
