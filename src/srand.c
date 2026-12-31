// FUNC 8005be1c 16 MAIN0
// MATCHING 8005be1c 16
// HEADERS tomba24
// Ported from psx_tomba (../psyq/libc2/rand.c, srand); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "psyq/rand.h"

extern u32 RAND_SEED;

int rand(void);

/* C library: sets the seed of rand. */
void srand(unsigned int seed) {
    RAND_SEED = seed;
}
