// VERSION SCES_01331_R0 sces01331r0 8006A05C 16
// AS.SCES_01331_R0 gnu
#if defined(VERSION_SCES_01331_R0)
// SCES_01331_R0 version: SCUS_94236 C of src/_padSetCmd_scus94236.c (_padSetCmd, twin score 1.000) [-O2 -G0] (tools/demo_sweep.py)
// Ported from psx_tomba (psyq/libpad/padcmd.c, _padSetCmd); MIT licence of the original project.
#include "padlocal_scus94236.h"
/* Sets the command that the controller port sends next, with its data and length. */
void _padSetCmd(padPort *arg0, unsigned char arg1, u8 *arg2, unsigned char arg3)
{
    arg0->command = arg1;
    arg0->payload_2c = arg2;
    arg0->payload_2c_len = arg3;
}
#endif
