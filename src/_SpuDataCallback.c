// FUNC 800758ac 36 MAIN0
// MATCHING 800758ac 36
// Ported from psx_tomba (psyq/libspu/s_dcb.c, _SpuDataCallback); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "libspu_internal.h"

/* Psy-Q libspu: sets the DMA callback of the sound transfers. */
void _SpuDataCallback(void (*arg0)()) { DMACallback(4, arg0); }
