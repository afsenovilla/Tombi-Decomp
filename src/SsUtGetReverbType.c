// FUNC 800712cc 16 MAIN0
// MATCHING 800712cc 16
// Ported from psx_tomba (psyq/libsnd/ut_rev.c, SsUtGetReverbType); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "libsnd_i.h"

s16 SsUtSetReverbType(s16 arg0);

/* Psy-Q libsnd: returns the type of reverb. */
s16 SsUtGetReverbType(void) { return _svm_rattr.mode; }
