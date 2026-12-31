// FUNC 80075ffc 36 MAIN0
// MATCHING 80075ffc 36
// Ported from psx_tomba (psyq/libspu/s_snv.c, SpuSetNoiseVoice); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "libspu_internal.h"

/* Psy-Q libspu: chooses the voices that play noise. */
void SpuSetNoiseVoice(s32 a, s32 b) { _SpuSetAnyVoice(a, b, 0xCA, 0xCB); }
