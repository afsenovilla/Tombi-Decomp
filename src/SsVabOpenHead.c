// FUNC 80074700 48 MAIN0
// MATCHING 80074700 48
// Ported from psx_tomba (psyq/libsnd/vs_vh.c, SsVabOpenHead); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "libsnd_i.h"

#define LEN(x) ((s32)(sizeof(x) / sizeof(*(x))))
#define NUM_VAB 16
extern long SpuMalloc(long size);
int _spu_getInTransfer(void);

/* Psy-Q libsnd: opens the header of a sound bank. */
s16 SsVabOpenHead(u8* arg1, s16 vabid) {
    return SsVabOpenHeadWithMode(arg1, vabid, 0, 0);
}

s16 SsVabOpenHeadSticky(u8* addr, s16 vabid, u32 sbaddr);

s16 SsVabFakeHead(u8* addr, s16 vabid, u32 sbaddr);

short SsVabOpenHeadWithMode( u_char* addr, short vabid, short mode, u_long sbaddr);

void SpuInit(void);
