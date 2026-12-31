// FUNC 8005bed4 100 MAIN0
// MATCHING 8005bed4 100
// HEADERS tomba24
// Ported from psx_tomba (../psyq/libc2/strcmp.c, strcmp); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"

/* C library: compares two strings. */
int strcmp(const char *a, const char *b)
{
    if ((a == NULL) || (b == NULL)) {
        if (a == b) {
            return 0;
        }
        return (a == NULL) ? -1 : 1;
    }
    while (*a == *b++) {
        if (*a++ == '\0') {
            return 0;
        }
    }
    b--;
    return *a - *b;
}
