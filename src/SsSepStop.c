// FUNC 80070294 44 MAIN0
// MATCHING 80070294 44
// Ported from psx_tomba (psyq/libsnd/ssstop.c, SsSepStop); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "libsnd_i.h"

void _SsSndStop(s16 arg0, s16 arg1);

void SsSeqStop(short seq_access_num);

/* Psy-Q libsnd: stops a SEP sequence. */
void SsSepStop(short sep_access_num, short arg1) {
    _SsSndStop(sep_access_num, arg1);
}
