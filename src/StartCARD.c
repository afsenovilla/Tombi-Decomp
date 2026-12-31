// FUNC 8005d2c8 56 MAIN0
// MATCHING 8005d2c8 56
// Ported from psx_tomba (psyq/libcard/init.c, StartCARD); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"

void InitCARD(long val);

/* Psy-Q libcard: starts the memory card driver's interrupts. */
void StartCARD(void) {
    EnterCriticalSection();
    StartCARD2();
    ChangeClearPAD(0);
    ExitCriticalSection();
    return;
}

void StopCARD(void);
