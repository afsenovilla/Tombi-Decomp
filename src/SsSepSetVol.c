// FUNC 80070674 56 MAIN0
// MATCHING 80070674 56
// Ported from psx_tomba (psyq/libsnd/ssvol.c, SsSepSetVol); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "libsnd_i.h"

void _SsSndSetVol(s32 arg0, s32 arg1, u16 arg2, u16 arg3);

void SsSeqSetVol(short arg0, short arg1, short arg2);

/* Psy-Q libsnd: sets the volume of a SEP sequence. */
void SsSepSetVol(s16 sep_access_num, s16 seq_num, s16 voll, s16 volr) {
    _SsVmSetSeqVol(
        sep_access_num | (seq_num << 8), voll & 0xFFFF, volr & 0xFFFF, 1);
}

void SsSeqGetVol(s16 access_num, s16 seq_num, s16* voll, s16* volr);
