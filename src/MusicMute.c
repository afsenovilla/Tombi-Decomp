// FUNC 8001f620 56 MAIN0
// MATCHING 8001f620 56
#include "globals.h"
extern void SsSeqSetVol(int, int, int);

/* Silences the background music by setting its sequence volume to 0. */
void MusicMute(void)
{
BGM_MUTED = 1; SsSeqSetVol(BGM_SEQ_ID, 0, 0);
}
