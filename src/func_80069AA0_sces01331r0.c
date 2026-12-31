// VERSION SCES_01331_R0 sces01331r0 80069AA0 200
// AS.SCES_01331_R0 gnu
#if defined(VERSION_SCES_01331_R0)
// SCES_01331_R0 version: SCUS_94236 C of src/func_800694FC_scus94236.c (func_800694FC_scus94236, twin score 1.000) [-O2 -G0] (tools/demo_sweep.py)
// Ported from psx_tomba (psyq/libpad/padmain.c, func_800694FC); MIT licence of the original project.
#include "padlocal_scus94236.h"
/* Psy-Q libpad: next step of the transfer with a controller, or of the next controller. */
void func_800694FC_scus94236(padPort* port)
{
    register int* index asm("$5") = &_padSioState;
    register int count;
    register int result;
    register int (*next)(void) asm("$2");
    count = *index;
    next = padIntFunc[count];
    *index = count + 1;
    result = next();
    if (result >= 0) {
        if (_padSioState) {
            setRC2wait(60);
            if (!_padClrIntSio0()) {
                _padFuncNextPort(-3);
            }
        }
        if (_padSioState >= 5) {
            _padSioState--;
        }
    } else {
        _padFuncNextPort(result);
    }
}
#endif
