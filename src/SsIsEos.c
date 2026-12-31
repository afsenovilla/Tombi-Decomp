// FUNC 8006c5bc 72 MAIN0
// MATCHING 8006c5bc 72
// HEADERS tomba24
// Ported from psx_tomba (../psyq/libsnd/ssloop.c, SsIsEos); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "libsnd_i.h"

void SsSetLoop(s16 access_num, s16 seq_num, s16 l_count);

/* Psy-Q libsnd: tells whether a sequence is still playing. */
s16 SsIsEos(s16 access_num, s16 seq_num) {
    struct SeqStruct* score = &_ss_score[access_num][seq_num];

    return score->unk2b;
}
