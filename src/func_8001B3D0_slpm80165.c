// VERSION SLPM_80165 slpm80165 8001B3D0 480
#if defined(VERSION_SLPM_80165)
// Demo version of PAL main0 8001B49C (areaMode4Handler.c): clearMenuState calls, no pad reset, exits to mode 7 (PAL 8).
typedef struct G { char pad[0x4c]; unsigned short w4c, w4e; } G;
extern G *TASK_C;
extern int DAT_8009c968[];
extern unsigned char DAT_1f8001c2;
extern volatile unsigned short PAD_PRESSED[];
extern volatile unsigned short DAT_8009d674;
extern unsigned short DAT_1f8001fc;
extern unsigned char DAT_800b1410;
extern unsigned char DAT_1f8001cf;
extern unsigned char DAT_8009c967;
extern unsigned char DAT_8009e375, DAT_8009e376, DAT_8009e377;
extern unsigned char DAT_8009f085, DAT_8009f086, DAT_8009f087;
extern void InitSubsystems(void);
extern void initHud(void);
extern void initPlayerAtSpawn(void);
extern void initSectionCamera(void);
extern void spawnSectionUnlayeredObjects(void);
extern void initHudState(void);
extern void startAreaBgm(void);
extern void areaMode4Tick(void);
extern unsigned char *allocObjectLayer7(void);

extern char D_800A2A18[];
extern void clearMenuState(char *);

/* Area task, mode 4: sets the area up on its first call, then runs areaMode4Tick every frame. */
void areaMode4Handler(void)
{
    unsigned char *q;
    char pad[8];
    switch (TASK_C->w4e) {
    case 0:
        InitSubsystems();
        initHud();
        initPlayerAtSpawn();
        initSectionCamera();
        spawnSectionUnlayeredObjects();
        initHudState();
        DAT_800b1410 = 0;
        clearMenuState(D_800A2A18);
        DAT_1f8001cf = 1;
        if (DAT_8009c967 != 1)
            startAreaBgm();
        TASK_C->w4e++;
        q = allocObjectLayer7();
        if (q != 0) {
            q[0] = 1;
            q[2] = 5;
            q[3] = 0;
            *(short *)(q + 0x12) = 0;
            *(short *)(q + 0x16) = 0;
            *(short *)(q + 0x1a) = 0;
        }
        break;
    case 1:
        DAT_8009c968[0]++;
        areaMode4Tick();
        if (DAT_1f8001c2 != 0 && (PAD_PRESSED[0] & 0x800) && (PAD_PRESSED[0] & 8))
            TASK_C->w4e = 3;
        break;
    case 2:
    case 3:
        clearMenuState(D_800A2A18);
        DAT_8009e375 = 0;
        DAT_8009e376 = 0;
        DAT_8009e377 = 0;
        DAT_8009f085 = 0;
        DAT_8009f086 = 0;
        DAT_8009f087 = 0;
        TASK_C->w4c = 7;
        TASK_C->w4e = 0;
        break;
    }
}
#endif
