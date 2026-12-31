// FUNC 80071150 64 MAIN0
// MATCHING 80071150 64
// Ported from psx_tomba (psyq/libsnd/ut_rdel.c, SsUtSetReverbDelay); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "libsnd_i.h"

/* Psy-Q libsnd: sets the delay of the reverb. */
void SsUtSetReverbDelay(short delay) {
    _svm_rattr.mask = SPU_REV_DELAYTIME;
    _svm_rattr.delay = delay;
    SpuSetReverbModeParam(&_svm_rattr);
}
