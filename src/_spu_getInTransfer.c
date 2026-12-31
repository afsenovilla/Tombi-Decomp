// FUNC 800773ec 24 MAIN0
// MATCHING 800773ec 24
// Ported from psx_tomba (psyq/libspu/s_it.c, _spu_getInTransfer); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "libspu_internal.h"

void _spu_setInTransfer(s32 arg0);

/* Psy-Q libspu: tells whether a transfer is in progress. */
int _spu_getInTransfer(void) { return _spu_inTransfer != 1; }
