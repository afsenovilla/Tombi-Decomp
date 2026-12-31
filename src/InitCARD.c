// FUNC 8005d274 84 MAIN0
// MATCHING 8005d274 84
// Ported from psx_tomba (psyq/libcard/init.c, InitCARD); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"

/* Psy-Q libcard: starts the memory card driver. */
void InitCARD(long val)
{
    ChangeClearPAD(0);
    EnterCriticalSection();
    InitCARD2(val);
    _patch_card();
    _patch_card2();
    ExitCriticalSection();
    return;
}

void StartCARD(void);

void StopCARD(void);
