// FUNC 8007595c 84 MAIN0
// MATCHING 8007595c 84
// Ported from psx_tomba (psyq/libspu/s_m_init.c, SpuInitMalloc); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "libspu_internal.h"

/* Psy-Q libspu: starts the sound memory manager. */
s32 SpuInitMalloc(s32 num, s8* top) {
    if (num > 0) {
        _spu_memList = top;
        _spu_memList[0].addr = 0x40001010;
        _spu_memList[0].size = (0x10000 << _spu_mem_mode_plus) - 0x1010;
        _spu_AllocLastNum = 0;
        _spu_AllocBlockNum = num;
        return num;
    }
    return 0;
}
