// FUNC 8006cf6c 176 MAIN0
// MATCHING 8006cf6c 176
// HEADERS tomba24
// Ported from psx_tomba (../psyq/libsnd/cc_64.c, _SsContDamper); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "libsnd_i.h"

s32 _SsReadDeltaValue(s16, s16);
void _SsVmDamperOff(void);
void _SsVmDamperOn(void);

/* Psy-Q libsnd: sequence control change: damper pedal. */
void _SsContDamper(s16 access_num, s16 seq_num, u8 data) {
    struct SeqStruct* score = &_ss_score[access_num][seq_num];

    if (data < 0x40) {
        _SsVmDamperOff();
    } else {
        _SsVmDamperOn();
    }
    score->delta_value = _SsReadDeltaValue(access_num, seq_num);
}
