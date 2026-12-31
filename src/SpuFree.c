// FUNC 80075f80 124 MAIN0
// MATCHING 80075f80 124
// Ported from psx_tomba (psyq/libspu/s_m_f.c, SpuFree); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "libspu_internal.h"

/* Psy-Q libspu: frees an area of sound memory. */
void SpuFree(unsigned long arg0) {
    s32 i;

    for (i = 0; i < _spu_AllocBlockNum; i++) {
        if (_spu_memList[i].addr & 0x40000000) {
            break;
        }
        if (_spu_memList[i].addr == arg0) {
            _spu_memList[i].addr |= 0x80000000;
            break;
        }
    }
    _spu_gcSPU();
}
