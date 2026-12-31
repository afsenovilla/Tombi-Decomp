// FUNC 8006c45c 232 MAIN0
// MATCHING 8006c45c 232
// Ported from psx_tomba (psyq/libsnd/ssinit.c, _SsInit); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "libsnd_i.h"

typedef void (*SndSsMarkCallbackProc)(short seq_no, short sep_no, short data);
extern SndSsMarkCallbackProc _SsMarkCallback[32][16];
static short D_80098280[8] = {
    0, 0, 0x1000, 0x3000, 0xbf,
};
static short D_80098290[16] = {
    0x3fff, 0x3fff,
};

/* Psy-Q libsnd: resets the sound hardware and the state of the library. */
void _SsInit(void) {
    u16* var_a2;
    int i, j;

    var_a2 = (u16*)0x1F801C00;
    for (i = 0; i < 24; i++) {
        for (j = 0; j < 8; j++) {
#ifdef VERSION_PC
            write_16(0x1F801C00 + (i * 8 + j) * 2, D_80098280[j], __FILE__,
                     __LINE__);
#else
            *var_a2++ = D_80098280[j];
#endif
        }
    }

    var_a2 = (u16*)0x1F801D80;
    for (i = 0; i < 16; i++) {
#ifdef VERSION_PC
        write_16(0x1F801D80 + i * 2, D_80098290[i], __FILE__, __LINE__);
#else
        *var_a2++ = D_80098290[i];
#endif
    }

    _SsVmInit(24);

    for (j = 0; j < 32; j++) {
        for (i = 0; i < 16; i++) {
            _SsMarkCallback[j][i] = 0;
        }
    }

    VBLANK_MINUS = 60;
    _snd_openflag = 0;
    _snd_ev_flag = 0;
}

void SsInitHot(void);
