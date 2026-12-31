// FUNC 800745dc 48 MAIN0
// MATCHING 800745dc 48
// Ported from psx_tomba (psyq/libsnd/vs_srv.c, SsSetReservedVoice); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "libsnd_i.h"

/* Psy-Q libsnd: sets how many voices the library may use. */
char SsSetReservedVoice(char voices) {
    if ((voices >= 0x19) || (voices == 0)) {
        return -1;
    }
    spuVmMaxVoice = voices;
    return spuVmMaxVoice;
}
