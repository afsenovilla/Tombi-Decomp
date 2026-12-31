// FUNC 800eb384 324 I0NFO
// MATCHING 800eb384 324
// VERSION SLPS_01144 info 800EC948 276
#if defined(VERSION_SLPS_01144)
#include "spad.h"
typedef struct { unsigned short w, h; unsigned char data[1]; } MapHdr;
extern short LoadClut(int addr, int a, int b);
extern short GetTPage(int a, int b, int c, int d);
extern short GetClut(int a, int b);
extern short D_800A4668, D_800A466A, D_800A466C, D_800A466E, D_800A4670, D_800A4672;
extern unsigned short D_800A4674[], D_800A4676[];
extern short D_800A4678[], D_800A467A[];
extern int D_800A467C[2];
extern unsigned char *OVERHEAD_MAP_TILES;

/* Loads the tile map and the palettes of the room. */
void func_800EC948(void)
{
    unsigned short *map = *(unsigned short **)0x1F800390;
    unsigned char *src;
    int i;
    D_800A4674[0] = map[0];
    D_800A4676[0] = map[1];
    D_800A4678[0] = map[0] >> 2;
    D_800A467A[0] = map[1] >> 2;
    src = (unsigned char *)(map + 2);
    for (i = 0; i < 0x4000; i++) {
        OVERHEAD_MAP_TILES[i] = *src++;
    }
    D_800A467C[0] = *(int *)0x1F800394;
    D_800A467C[1] = D_800A467C[0] + 0x220;
    D_800A4668 = GetTPage(1, 0, 0x300, 0);
    D_800A466A = LoadClut(D_800A467C[0] + 0x14, 0x80, 0x1FE);
    D_800A4670 = GetTPage(1, 0, 0x380, 0);
    D_800A4672 = GetClut(0x80, 0x1FE);
}
#else
#include "spad.h"
typedef struct { unsigned short w, h; unsigned char data[1]; } MapHdr;
extern short LoadClut(int addr, int a, int b);
extern short GetTPage(int a, int b, int c, int d);
extern short GetClut(int a, int b);
extern short D_800A4668, D_800A466A, D_800A466C, D_800A466E, D_800A4670, D_800A4672;
extern unsigned short D_800A4674[], D_800A4676[];
extern short D_800A4678[], D_800A467A[];
extern int D_800A467C[2];
extern unsigned char *OVERHEAD_MAP_TILES;

/* Loads the tile map and the palettes of the room. */
void overheadLoadMapTiles(void)
{
    unsigned short *map = *(unsigned short **)0x1F800390;
    unsigned char *src;
    int i;
    D_800A4674[0] = map[0];
    D_800A4676[0] = map[1];
    D_800A4678[0] = map[0] >> 2;
    D_800A467A[0] = map[1] >> 2;
    src = (unsigned char *)(map + 2);
    for (i = 0; i < 0x4000; i++) {
        OVERHEAD_MAP_TILES[i] = *src++;
    }
    D_800A467C[0] = *(int *)0x1F800394;
    D_800A467C[1] = D_800A467C[0] + 0x220;
    D_800A4668 = GetTPage(1, 0, 0x300, 0);
    D_800A466A = LoadClut(D_800A467C[0] + 0x14, 0x80, 0x1FE);
    D_800A466C = GetTPage(1, 0, 0x380, 0);
    D_800A466E = GetClut(0x80, 0x1FE);
    D_800A4670 = GetTPage(1, 0, 0x40, 0);
    D_800A4672 = GetClut(0x80, 0x1FE);
}
#endif
