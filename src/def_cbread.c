// FUNC 80064cec 40 MAIN0
// MATCHING 80064cec 40
// Ported from psx_tomba (psyq/libcd/event.c, def_cbread); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "psyq/libcd.h"
#include "psyq/kernel.h"

void def_cbsync(u_char intr, u_char* result);
void def_cbready(u_char intr, u_char* result);
void def_cbread(u_char intr, u_char* result);

int CdInit(void);

void def_cbsync(u_char intr, u_char* result);

void def_cbready(u_char intr, u_char* result);

/* Psy-Q libcd: default callback of a data transfer: delivers the BIOS event that marks its end. */
void def_cbread(u_char intr, u_char* result) {
    DeliverEvent(HwCdRom, EvSpDR);
}
