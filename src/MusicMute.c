// FUNC 8001f620 56 MAIN0
// MATCHING 8001f620 56
#include "globals.h"
extern void FUN_80070644(int, int, int); /* SsSeqSetVol */

/* Silences the background music by setting its sequence volume to 0. */
void MusicMute(void)
{
BGM_MUTED = 1; FUN_80070644(BGM_SEQ_ID, 0, 0);
}
