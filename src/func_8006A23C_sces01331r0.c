// VERSION SCES_01331_R0 sces01331r0 8006A23C 56
// AS.SCES_01331_R0 gnu
#if defined(VERSION_SCES_01331_R0)
// SCES_01331_R0 version: SCUS_94236 C of src/_padGetActSize_scus94236.c (_padGetActSize, twin score 1.000) [-O2 -G0] (tools/demo_sweep.py)
// Ported from psx_tomba (psyq/libpad/padcmd.c, _padGetActSize); MIT licence of the original project.
#include "padlocal_scus94236.h"
/* Psy-Q libpad: bytes of buffer needed for a controller's mode, actuator and combination tables. */
int _padGetActSize(padPort *arg0) {
    int first;
    int second;
    int responseBytes;
    int base;
    int raw_first;
    int raw_second;

    raw_first = arg0->modeCount;
    raw_second = arg0->actuatorCount;
    base = arg0->combinationStorageBytes;

    first = raw_first + 1;
    first >>= 1;
    first <<= 2;

    responseBytes = (raw_second << 2) + raw_second;
    second = (responseBytes + 3) & 0xFFC;
    second += 4;

    first += second;
    return first + base;
}
#endif
