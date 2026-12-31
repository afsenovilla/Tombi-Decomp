// FUNC 8006c374 36 MAIN0
// MATCHING 8006c374 36
// Ported from psx_tomba (psyq/libsnd/ssclose.c, SsSepClose); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "libsnd_i.h"

void _SsClose(s16 seq_sep_num);

void SsSeqClose(short seq_access_num);

/* Psy-Q libsnd: closes SEP sequence data. */
void SsSepClose(short sep_access_num) { _SsClose(sep_access_num); }

void SsEnd(void);
