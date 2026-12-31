// FUNC 8006c914 128 MAIN0
// MATCHING 8006c914 128
// HEADERS tomba24
// Ported from psx_tomba (../psyq/libsnd/cc_0.c, _SsContBankChange); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "libsnd_i.h"

s32 _SsReadDeltaValue(s16, s16);

/* Psy-Q libsnd: sequence control change: changes the sound bank. */
void _SsContBankChange(s16 access_num, s16 seq_num) {
    struct SeqStruct* score = &_ss_score[access_num][seq_num];

    score->unk4c = *score->read_pos++;
    score->delta_value = _SsReadDeltaValue(access_num, seq_num);
}
