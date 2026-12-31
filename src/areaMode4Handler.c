// FUNC 8001b49c 484 MAIN0
// MATCHING 8001b49c 484
// VERSION SLPM_80165 slpm80165 8001B080 480
// VERSION SLPS_01144 slps01144 8001AF3C 444
#if defined(VERSION_SLPM_80165)
// Demo version of PAL main0 8001B49C (areaMode4Handler.c): clearMenuState calls, no pad reset, exits to mode 7 (PAL 8).
typedef struct G { char pad[0x4c]; unsigned short w4c, w4e; } G;
extern G *TASK_C;
extern int GAME_TOTAL_TIME_PLAYED[];
extern unsigned char DEBUG_SKIP_STEP;
extern volatile unsigned short PAD_PRESSED[];
extern volatile unsigned short PAD_PRESSED_PREV;
extern unsigned short JOYPAD_STATE;
extern unsigned char HUD_STATE;
extern unsigned char DAT_1f8001cf;
extern unsigned char GAME_KEEP_BGM;
extern unsigned char DISPLAY_BUFFER_0_BG_R, DISPLAY_BUFFER_0_BG_G, DISPLAY_BUFFER_0_BG_B;
extern unsigned char DISPLAY_BUFFER_1_BG_R, DISPLAY_BUFFER_1_BG_G, DISPLAY_BUFFER_1_BG_B;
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
        HUD_STATE = 0;
        clearMenuState(D_800A2A18);
        DAT_1f8001cf = 1;
        if (GAME_KEEP_BGM != 1)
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
        GAME_TOTAL_TIME_PLAYED[0]++;
        areaMode4Tick();
        if (DEBUG_SKIP_STEP != 0 && (PAD_PRESSED[0] & 0x800) && (PAD_PRESSED[0] & 8))
            TASK_C->w4e = 3;
        break;
    case 2:
    case 3:
        clearMenuState(D_800A2A18);
        DISPLAY_BUFFER_0_BG_R = 0;
        DISPLAY_BUFFER_0_BG_G = 0;
        DISPLAY_BUFFER_0_BG_B = 0;
        DISPLAY_BUFFER_1_BG_R = 0;
        DISPLAY_BUFFER_1_BG_G = 0;
        DISPLAY_BUFFER_1_BG_B = 0;
        TASK_C->w4c = 7;
        TASK_C->w4e = 0;
        break;
    }
}
#elif defined(VERSION_SLPS_01144)
// VERSION SLPS_01144 slps01144 8001AF3C 444
#if defined(VERSION_SLPS_01144)
typedef struct G { char pad[0x4c]; unsigned short w4c, w4e; } G;
extern G *TASK_C;
extern int GAME_TOTAL_TIME_PLAYED[];
extern unsigned char DEBUG_SKIP_STEP;
extern volatile unsigned short PAD_PRESSED[];
extern volatile unsigned short PAD_PRESSED_PREV;
extern unsigned short JOYPAD_STATE;
extern unsigned char HUD_STATE;
extern unsigned char DAT_1f8001cf;
extern unsigned char GAME_KEEP_BGM;
extern unsigned char DISPLAY_BUFFER_0_BG_R, DISPLAY_BUFFER_0_BG_G, DISPLAY_BUFFER_0_BG_B;
extern unsigned char DISPLAY_BUFFER_1_BG_R, DISPLAY_BUFFER_1_BG_G, DISPLAY_BUFFER_1_BG_B;
extern void InitSubsystems(void);
extern void initHud(void);
extern void initPlayerAtSpawn(void);
extern void initSectionCamera(void);
extern void spawnSectionUnlayeredObjects(void);
extern void initHudState(void);
extern void startAreaBgm(void);
extern void areaMode4Tick(void);
extern unsigned char *allocObjectLayer7(void);

/* Area task, mode 4: sets the area up on its first call, then runs areaMode4Tick every frame. */
void func_8001AF3C(void)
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
        HUD_STATE = 0;
        DAT_1f8001cf = 1;
        if (GAME_KEEP_BGM != 1)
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
        GAME_TOTAL_TIME_PLAYED[0]++;
        areaMode4Tick();
        if (DEBUG_SKIP_STEP != 0 && (PAD_PRESSED[0] & 0x800) && (PAD_PRESSED[0] & 8))
            TASK_C->w4e = 3;
        break;
    case 2:
    case 3:
        DISPLAY_BUFFER_0_BG_R = 0;
        DISPLAY_BUFFER_0_BG_G = 0;
        DISPLAY_BUFFER_0_BG_B = 0;
        DISPLAY_BUFFER_1_BG_R = 0;
        DISPLAY_BUFFER_1_BG_G = 0;
        DISPLAY_BUFFER_1_BG_B = 0;
        TASK_C->w4c = 8;
        TASK_C->w4e = 0;
        break;
    }
}
#endif
#else
typedef struct G { char pad[0x4c]; unsigned short w4c, w4e; } G;
extern G *TASK_C;
extern int GAME_TOTAL_TIME_PLAYED[];
extern unsigned char DEBUG_SKIP_STEP;
extern volatile unsigned short PAD_PRESSED[];
extern volatile unsigned short PAD_PRESSED_PREV;
extern unsigned short JOYPAD_STATE;
extern unsigned char HUD_STATE;
extern unsigned char DAT_1f8001cf;
extern unsigned char GAME_KEEP_BGM;
extern unsigned char DISPLAY_BUFFER_0_BG_R, DISPLAY_BUFFER_0_BG_G, DISPLAY_BUFFER_0_BG_B;
extern unsigned char DISPLAY_BUFFER_1_BG_R, DISPLAY_BUFFER_1_BG_G, DISPLAY_BUFFER_1_BG_B;
extern void InitSubsystems(void);
extern void initHud(void);
extern void initPlayerAtSpawn(void);
extern void initSectionCamera(void);
extern void spawnSectionUnlayeredObjects(void);
extern void initHudState(void);
extern void startAreaBgm(void);
extern void areaMode4Tick(void);
extern unsigned char *allocObjectLayer7(void);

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
        HUD_STATE = 0;
        DAT_1f8001cf = 1;
        if (GAME_KEEP_BGM != 1)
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
        PAD_PRESSED_PREV = 0;
        JOYPAD_STATE = 0;
        PAD_PRESSED[0] = PAD_PRESSED_PREV;
        break;
    case 1:
#ifdef PORT2
        { extern int port_play_time_tick(void); if (port_play_time_tick()) GAME_TOTAL_TIME_PLAYED[0]++; }   /* --hz 60: play time in 1/50 s */
#else
        GAME_TOTAL_TIME_PLAYED[0]++;
#endif
        areaMode4Tick();
        if (DEBUG_SKIP_STEP != 0 && (PAD_PRESSED[0] & 8) && (PAD_PRESSED[0] & 0x800))
            TASK_C->w4e = 3;
        break;
    case 2:
    case 3:
        DISPLAY_BUFFER_0_BG_R = 0;
        DISPLAY_BUFFER_0_BG_G = 0;
        DISPLAY_BUFFER_0_BG_B = 0;
        DISPLAY_BUFFER_1_BG_R = 0;
        DISPLAY_BUFFER_1_BG_G = 0;
        DISPLAY_BUFFER_1_BG_B = 0;
        TASK_C->w4c = 8;
        TASK_C->w4e = 0;
        break;
    }
}
#endif
