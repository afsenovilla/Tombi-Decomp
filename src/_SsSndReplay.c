// FUNC 8007009c 104 MAIN0
// MATCHING 8007009c 104
// Ported from psx_tomba (psyq/libsnd/replay.c, _SsSndReplay); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "libsnd_i.h"

/* Psy-Q libsnd: resumes a paused sequence. */
void _SsSndReplay(s16 arg0, s16 arg1) {
    struct SeqStruct* p;

    p = &_ss_score[arg0][arg1];
    p->unk2b = 1;
    _ss_score[arg0][arg1].unk90 &= ~8;
}
