// FUNC 800674a0 184 MAIN0
// MATCHING 800674a0 184
// Ported from psx_tomba (psyq/libcd/c_007.c, StFreeRing); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "psyq/libcd.h"

extern int StRingIdx3;
extern StHEADER* ST_RING_ADDR;
extern int ST_RING_SIZE;

/* Psy-Q libcd streaming: frees the frame that has been used. */
u_long StFreeRing(u_long *base)
{
    int temp_a1;
    int i;
    short nSectors;
    StHEADER* temp_v0;
    StHEADER* temp_v0_2;

    temp_a1 = (base - (u_long*)&ST_RING_ADDR[ST_RING_SIZE]) / 504;
    temp_v0 = &ST_RING_ADDR[temp_a1];
    nSectors = ST_RING_ADDR[temp_a1].nSectors;
    if ((short)temp_v0->id != 4) {
        return 1;
    }
    for (i = 0; i < nSectors; i++) {
        temp_v0_2 = &ST_RING_ADDR[i+temp_a1];
        *(short*)temp_v0_2 = 0;
    }
    StRingIdx3 = i+temp_a1;
    return 0;
}
