// FUNC 8006ea90 56 MAIN0
// MATCHING 8006ea90 56
// Ported from psx_tomba (psyq/libsnd/ssplay.c, SsSeqPlay); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "libsnd_i.h"

/* Psy-Q libsnd: plays a sequence. */
void SsSeqPlay(short seq_access_num, char play_mode, short l_count) {
    Snd_SetPlayMode(seq_access_num, 0, play_mode, l_count);
}

void SsSepPlay( short sep_access_num, short seq_num, char play_mode, short l_count);

void SsQuit(void);
