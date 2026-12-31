// VERSION SCES_01331_R0 sces01331r0 8006AAC8 192
// AS.SCES_01331_R0 gnu
#if defined(VERSION_SCES_01331_R0)
// SCES_01331_R0 version: SCUS_94236 C of src/func_8006A524_scus94236.c (func_8006A524_scus94236, twin score 1.000) [-O2 -G0] (tools/demo_sweep.py)
// Ported from psx_tomba (psyq/libpad/padif.c, func_8006A524); MIT licence of the original project.
#include "padlocal_scus94236.h"
/* Psy-Q libpad: reads the number of data blocks that the controller will send. */
int func_8006A524_scus94236(padPort *obj) {
    int result;
    int blockCount;
    int value;

    if (D_80097590 != 0) {
        _padFuncSendAuto(obj->subPorts + 2);
        _padFuncSendAuto(obj->subPorts + 3);
    }

    value = 0;
    if (obj->command == 0) {
        value = _padModeMtap;
    }

    result = func_8006979C(obj, value);
    if (result < 0) {
        return result;
    }
    if ((result & 0xF0) == 0) {
        return -9;
    }

    blockCount = (result & 0xF) << 1;
    D_80097588 = blockCount;
    if (blockCount == 0) {
        D_80097588 = 0x20;
    }
    return 0;
}
#endif
