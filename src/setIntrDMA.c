// FUNC 80068ea8 168 MAIN0
// MATCHING 80068ea8 168
// Ported from psx_tomba (psyq/libetc/intr_dma.c, setIntrDMA); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"

typedef void (*Callback)();

Callback setIntrDMA(int index, Callback callback);
void trapIntrDMA(void);
void DMA_memclr(int* ptr, int size);

extern char* D_80016264[];
extern char* D_80016280[];
extern volatile unsigned long* dma_dicr;
extern Callback dma_callbacks[8];
extern unsigned long* D_80097500;

void* startIntrDMA(void);

void trapIntrDMA(void);

/* Psy-Q libetc: sets the handler of a DMA channel. */
Callback setIntrDMA(int index, Callback callback) {
    Callback prev = dma_callbacks[index];
    if (callback != prev) {
        if (callback != 0) {
            dma_callbacks[index] = callback;
            *dma_dicr = (*dma_dicr & 0xFFFFFF) | 0x800000 | ((1 << (index + 0x10)));
        } else {
            dma_callbacks[index] = 0;
            *dma_dicr = ((*dma_dicr & 0xFFFFFF) | 0x800000) & ~(1 << (index + 0x10));
        }
    }
    return prev;
}

void DMA_memclr(int* ptr, int size);
