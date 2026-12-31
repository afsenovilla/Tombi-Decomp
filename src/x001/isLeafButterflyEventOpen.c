// FUNC 8013b504 24 X001
// MATCHING 8013b504 24
#include "gcd.h"

/* Returns 1 while the leaf butterfly event is not complete. */
int isLeafButterflyEventOpen(void)
{
    return GCD.bce56 != 0xff;
}
