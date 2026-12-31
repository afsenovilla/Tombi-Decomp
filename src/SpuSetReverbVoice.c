// FUNC 80076e94 36 MAIN0
// MATCHING 80076e94 36
// Ported from psx_tomba (psyq/libspu/s_srv.c, SpuSetReverbVoice); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "libspu_internal.h"

/* Psy-Q libspu: chooses the voices that have reverb. */
u_long SpuSetReverbVoice(long on_off, u_long voice_bit) {
    return _SpuSetAnyVoice(on_off, voice_bit, 0xCC, 0xCD);
}
