// FUNC 800671bc 148 MAIN0
// MATCHING 800671bc 148
// Ported from psx_tomba (psyq/libcd/cdread2.c, CdRead2); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "psyq/libcd.h"

extern s32 StMode;

void StCdInterrupt2(u_char intr, u_char* result);
void data_ready_callback();

/* Psy-Q libcd: starts reading sectors in streaming mode, for movies. */
int CdRead2(long mode) {
    u8 param = mode;
    CdControl(CdlSetmode, &param, NULL);
    if (mode & CdlModeStream) {
        if (mode & CdlModeSize1) {
            StMode = 0;
        } else {
            StMode = 1;
        }
        CdDataCallback(data_ready_callback);
        CdReadyCallback(StCdInterrupt2);
    }
    return CdControl(CdlReadS, NULL, NULL);
}

void StCdInterrupt2(u_char intr, u_char* result);
