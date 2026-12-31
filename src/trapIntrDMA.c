// FUNC 80068d24 388 MAIN0
// MATCHING 80068d24 388
// Ported from psx_tomba (psyq/libetc/intr_dma.c, trapIntrDMA); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"

typedef void (*Callback)();

Callback setIntrDMA(int index, Callback callback);
void trapIntrDMA(void);
void DMA_memclr(int* ptr, int size);

extern char* D_800162A8[];
extern char* D_800162C4[];
extern volatile unsigned long* dma_dicr;
static Callback D_8009817C[8] = {   /* dma_callbacks */
    0,
};
extern unsigned long* dma_madr;

void* startIntrDMA(void);

/* Psy-Q libetc: calls the handler of each DMA channel that has finished. */
void trapIntrDMA(void) {
    u32 mask;
    int i;

    while((mask = ((u32) *dma_dicr >> 24) & 0x7f) != 0) {
        for (i = 0; mask != 0 && i < 7; i++, mask >>= 1) {
            if (mask & 1) {
                *dma_dicr &= (0xffffff | (1 << (i + 24)));
                if (D_8009817C[i] != 0) {
                     D_8009817C[i]();
                }
            }
        }
    }
    if (((*dma_dicr & 0xFF000000) == 0x80000000) || (*dma_dicr & 0x8000)) {
        printf(D_800162A8, *dma_dicr);
        for (i = 0; i < 7; i++) {
            printf(D_800162C4, i, dma_madr[4 * i]);
        }
    }
}

Callback setIntrDMA(int index, Callback callback);

void DMA_memclr(int* ptr, int size);
