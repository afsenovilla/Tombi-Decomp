// FUNC 80067250 32 MAIN0
// MATCHING 80067250 32
// Ported from psx_tomba (psyq/libcd/cdread2.c, StCdInterrupt2); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "psyq/libcd.h"

extern s32 D_8009BC7C;

void StCdInterrupt2(u_char intr, u_char* result);
void data_ready_callback();

int CdRead2(long mode);

/* Psy-Q libcd streaming: ends a pending sector transfer. */
void StCdInterrupt2(u_char intr, u_char* result) {
    StCdInterrupt();
}
