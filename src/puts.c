// FUNC 80066b78 80 MAIN0
// MATCHING 80066b78 80
// HEADERS tomba24
// Ported from psx_tomba (../psyq/libc2/puts.c, puts); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"

void putchar(char c);

/* C library: prints a string to the debug output. */
void puts(char* s) {
    char c;

    if (s == NULL) {
        s = "<NULL>";
    }
    while ((c = *s++) != 0) {
        putchar(c);
    }
}
