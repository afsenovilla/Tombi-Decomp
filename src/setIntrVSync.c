// FUNC 80068c7c 44 MAIN0
// MATCHING 80068c7c 44
// Ported from psx_tomba (psyq/libetc/intr_vb.c, setIntrVSync); MIT licence of the original project.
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

void trapIntrVSync(void);

/* Psy-Q libetc: sets one of the vertical blank handlers. */
void setIntrVSync(int index, void (*callback)(void))
{
    if (callback != vb_callbacks[index]) {
        vb_callbacks[index] = callback;
    }
}

void VSync_memclr(s32* mem, int len);
