// FUNC 8007460c 132 MAIN0
// MATCHING 8007460c 132
// Ported from psx_tomba (psyq/libsnd/vs_vab.c, SsVabClose); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "libsnd_i.h"

/* Psy-Q libsnd: closes a sound bank. */
void SsVabClose(s16 vabid) {
    if ((vabid >= 0 && vabid < 0x10) && (_svm_vab_used[vabid] == 1)) {
        SpuFree(_svm_vab_start[vabid]);
        _svm_vab_used[vabid] = 0;
        _svm_vab_count -= 1;
    }
}
