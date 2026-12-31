// FUNC 800eb50c 416 X017
// MATCHING 800eb50c 416
typedef struct { char p[0x1e]; unsigned short w1e; } NN;
typedef struct { unsigned short w; short idx; void **ptrs; int pad; } E;
extern E FLASH_EFFECT_DEFS_BY_AREA[];
extern unsigned short GAME[];
extern int SPR_DATA[];
extern unsigned char PLAYER_DRAW_DEPTH;
extern char *PLAYER_HELD_OBJECT;
extern char *FUN_80018448(void); /* ObjAlloc */
extern void FUN_8001fe6c(char *); /* AnimLoadDuration */

/* Creates a large flash of light at a position, with the graphics of the current area. */
void spawnFlashEffect(short a, int x, int y, int z)
{
    char *n;
    n = FUN_80018448();
    if (n != 0) {
        n[0] = 1;
        n[2] = 0x1b;
        *(int *)(n + 0x10) = x << 16;
        *(int *)(n + 0x14) = y << 16;
        n[3] = a;
        *(int *)(n + 0x18) = z << 16;
        ((NN *)n)->w1e = FLASH_EFFECT_DEFS_BY_AREA[GAME[0]].w;
        *(int *)(n + 0x3c) = SPR_DATA[FLASH_EFFECT_DEFS_BY_AREA[GAME[0]].idx];
        if (a == 2 && *(int *)GAME == 0x50000) a = 3;
        *(void **)(n + 0x24) = FLASH_EFFECT_DEFS_BY_AREA[GAME[0]].ptrs[a];
        FUN_8001fe6c(n);
        n[0xd] = 0;
        n[0xa] = 2;
        n[0x68] = 0;
        n[0x1c] |= 0x80;
        n[0xf] = PLAYER_DRAW_DEPTH - 1;
        if (a == 0) PLAYER_HELD_OBJECT = n;
    }
}
