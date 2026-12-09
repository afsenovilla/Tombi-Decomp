// VERSION SCES_01331_R0 sces01331r0 8006B24C 16
// AS.SCES_01331_R0 gnu
#if defined(VERSION_SCES_01331_R0)
// SCES_01331_R0 version: SCUS_94236 C of src/func_8006ACA8_scus94236.c (func_8006ACA8_scus94236, twin score 1.000) [-O2 -G0] (tools/demo_sweep.py)
// Portado de psx_tomba (psyq/libpad/padportd.c, func_8006ACA8); licencia MIT del proyecto original.
#include "padlocal_scus94236.h"
void func_8006ACA8_scus94236(padPort *obj) {
    u8 command;

    command = obj->command;
    obj->command = 0;
    obj->saved_command = command;
}
#endif
