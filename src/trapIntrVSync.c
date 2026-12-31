// FUNC 80068c04 120 MAIN0
// MATCHING 80068c04 120
// Ported from psx_tomba (psyq/libetc/intr_vb.c, trapIntrVSync); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"

extern void InterruptCallback(int, void (*)());
void trapIntrVSync(void);
extern void setIntrVSync(int, void (*)(void));
void VSync_memclr(s32*, int);
extern volatile int Vcount;
extern int* D_800974D8;
void setIntrVSync(int index, void (*callback)(void));

extern void (*vb_callbacks[8])(void);

void* startIntrVSync(void);

/* Psy-Q libetc: counts the vertical blank and calls its handlers. */
void trapIntrVSync(void) {
    void (**cb)();
    s32 i;

    i = 0;
    cb = vb_callbacks;
    Vcount += 1;
    (void)Vcount;
    do {
        if (cb[i] != 0) {
            cb[i]();
        }
        i += 1;
    } while (i < 8);
}

void setIntrVSync(int index, void (*callback)(void));

void VSync_memclr(s32* mem, int len);
