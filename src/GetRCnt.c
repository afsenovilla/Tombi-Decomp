// FUNC 8006f044 56 MAIN0
// MATCHING 8006f044 56
// Ported from psx_tomba (psyq/libsnd/ut_roff.c, GetRCnt); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "libsnd_i.h"

typedef struct {
    u_short currentVal;
    short : 16;
    u_short mode;
    short : 16;
    u_short targetVal;
    short : 16;
    int : 32;
} RootCounter;
extern int (*_interruptReg)[2];
extern volatile RootCounter (*_rootCounter0)[3];
extern long _interruptMasks[4];

void SsStart2(void);

void _SsTrapIntrVSync(void);

void _SsSeqCalledTbyT_1per2(void);

long SetRCnt(u_long counter, u_short targetVal, long mode);

/* Psy-Q libapi: returns the value of a root counter. */
long GetRCnt(u_long spec) {
    int i = spec & 0xFFFF;
    if (i >= 3) {
        return 0;
    }
    return (*_rootCounter0)[i].currentVal;
}

long StartRCnt(u_long spec);

INCLUDE_ASM("asm/scus_942.36/nonmatchings/psyq/libsnd/ut_roff", func_8006E5F4);

long ResetRCnt(u_long spec);

