/* A block of the port's own pixels put into the VRAM while some primitives are drawn (runtime/link.c, shims/gpu.c) */
#ifndef PORT_VRAM_BLOCK_H
#define PORT_VRAM_BLOCK_H
typedef struct { short x, y, w, h; const unsigned short *data; } VramOp;
#define BW 16
#define BH 92
typedef struct { VramOp op; unsigned short px[BH][BW]; } Block;
extern char *NEXT_PRIM;
/* the primitives added since NEXT_PRIM was `first` are drawn with `op`'s block in the VRAM */
void port_vram_wrap(char *first, const VramOp *op);
#endif
