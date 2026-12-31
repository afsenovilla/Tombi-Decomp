// FUNC 800673b8 96 MAIN0
// MATCHING 800673b8 96
// Ported from psx_tomba (psyq/libcd/c_003.c, StGetBackloc); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "psyq/libcd.h"

extern volatile s8* D_80096340;
extern volatile s8* D_8009634C;
extern CdlLOC previous_frame_location;
extern int next_frameid;
extern void (*D_8009C85C)(void);
extern int D_8009CA08;
extern int StMode;
extern int D_800A15CC;
extern int D_800A15D0;
extern StHEADER* D_800A326C;

void StUnSetRing(void);

void data_ready_callback(void);

/* Psy-Q libcd streaming: returns the disc position of the last sector. */
int StGetBackloc(CdlLOC* loc)
{
    if (StMode != 0) return -1;
    CdIntToPos(CdPosToInt(&previous_frame_location) + 1, loc);
    return next_frameid;
}
