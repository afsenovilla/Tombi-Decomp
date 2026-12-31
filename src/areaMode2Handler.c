// FUNC 8001ab18 452 MAIN0
// MATCHING 8001ab18 452
// VERSION SLPS_01144 slps01144 8001A730 412
#if defined(VERSION_SLPS_01144)
typedef struct Th { char pad[0x4c]; short b; unsigned short c; } Th;
extern Th *TASK_C;
extern char DEBUG_SKIP_STEP, DAT_1f8001cf;
extern unsigned short JOYPAD_STATE;
extern int GAME_TOTAL_TIME_PLAYED[];
extern unsigned char GAME_KEEP_BGM;
extern int GAME;
extern volatile unsigned short PAD_PRESSED[], PAD_PRESSED_PREV;
extern char HUD_STATE;
extern char DISPLAY_BUFFER_0_BG_R, DISPLAY_BUFFER_0_BG_G, DISPLAY_BUFFER_0_BG_B, DISPLAY_BUFFER_1_BG_R, DISPLAY_BUFFER_1_BG_G, DISPLAY_BUFFER_1_BG_B;
extern void InitSubsystems(void);
extern void initHud(void);
extern void initPlayerAtSpawn(void);
extern void initSectionCamera(void);
extern void spawnSectionUnlayeredObjects(void);
extern void initHudState(void);
extern void startAreaBgm(void);
extern void areaMode2Tick(void);

/* Area task, mode 2 (normal side-view play): sets the area up on its first call, then runs one game frame
 * per call. */
void func_8001A730(void)
{
    Th *t = TASK_C;
    volatile Th *u;
    char pad[4];
    switch (t->c) {
    case 0:
        InitSubsystems();
        initHud();
        DAT_1f8001cf = 1;
        initPlayerAtSpawn();
        initSectionCamera();
        spawnSectionUnlayeredObjects();
        initHudState();
        HUD_STATE = 0;
        if (GAME_KEEP_BGM != 1 || GAME == 0x30000)
            startAreaBgm();
        TASK_C->c = TASK_C->c + 1;
        break;
    case 1:
#ifdef PORT2
        { extern int port_play_time_tick(void); if (port_play_time_tick()) GAME_TOTAL_TIME_PLAYED[0]++; }   /* --hz 60: play time in 1/50 s */
#else
        GAME_TOTAL_TIME_PLAYED[0] = GAME_TOTAL_TIME_PLAYED[0] + 1;
#endif
        areaMode2Tick();
        if (DEBUG_SKIP_STEP != 0 && (PAD_PRESSED[0] & 0x800) != 0 && (PAD_PRESSED[0] & 8) != 0)
            TASK_C->c = 2;
        break;
    case 2:
        DISPLAY_BUFFER_0_BG_R = 0;
        DISPLAY_BUFFER_0_BG_G = 0;
        DISPLAY_BUFFER_0_BG_B = 0;
        DISPLAY_BUFFER_1_BG_R = 0;
        DISPLAY_BUFFER_1_BG_G = 0;
        DISPLAY_BUFFER_1_BG_B = 0;
        t->b = 8;
        t->c = 0;
        break;
    }
}
#else
typedef struct Th { char pad[0x4c]; short b; unsigned short c; } Th;
extern Th *TASK_C;
extern char DEBUG_SKIP_STEP, DAT_1f8001cf;
extern unsigned short JOYPAD_STATE;
extern int GAME_TOTAL_TIME_PLAYED[];
extern unsigned char GAME_KEEP_BGM;
extern int GAME;
extern volatile unsigned short PAD_PRESSED[], PAD_PRESSED_PREV;
extern char HUD_STATE;
extern char DISPLAY_BUFFER_0_BG_R, DISPLAY_BUFFER_0_BG_G, DISPLAY_BUFFER_0_BG_B, DISPLAY_BUFFER_1_BG_R, DISPLAY_BUFFER_1_BG_G, DISPLAY_BUFFER_1_BG_B;
extern void InitSubsystems(void);
extern void initHud(void);
extern void initPlayerAtSpawn(void);
extern void initSectionCamera(void);
extern void spawnSectionUnlayeredObjects(void);
extern void initHudState(void);
extern void startAreaBgm(void);
extern void areaMode2Tick(void);

/* Area task, mode 2 (normal side-view play): sets the area up on its first call, then runs one game frame
 * per call. */
void areaMode2Handler(void)
{
    Th *t = TASK_C;
    volatile Th *u;
    char pad[4];
    switch (t->c) {
    case 0:
        InitSubsystems();
        initHud();
        DAT_1f8001cf = 1;
        initPlayerAtSpawn();
        initSectionCamera();
        spawnSectionUnlayeredObjects();
        initHudState();
        HUD_STATE = 2;
        if (GAME_KEEP_BGM != 1 || GAME == 0x30000)
            startAreaBgm();
        u = TASK_C;
        JOYPAD_STATE = 0;
        u->c = u->c + 1;
        PAD_PRESSED[0] = PAD_PRESSED_PREV = 0;
        break;
    case 1:
#ifdef PORT2
        { extern int port_play_time_tick(void); if (port_play_time_tick()) GAME_TOTAL_TIME_PLAYED[0]++; }   /* --hz 60: play time in 1/50 s */
#else
        GAME_TOTAL_TIME_PLAYED[0] = GAME_TOTAL_TIME_PLAYED[0] + 1;
#endif
        areaMode2Tick();
        if (DEBUG_SKIP_STEP != 0 && (PAD_PRESSED[0] & 8) != 0 && (PAD_PRESSED[0] & 0x800) != 0)
            TASK_C->c = 2;
        break;
    case 2:
        DISPLAY_BUFFER_0_BG_R = 0;
        DISPLAY_BUFFER_0_BG_G = 0;
        DISPLAY_BUFFER_0_BG_B = 0;
        DISPLAY_BUFFER_1_BG_R = 0;
        DISPLAY_BUFFER_1_BG_G = 0;
        DISPLAY_BUFFER_1_BG_B = 0;
        t->b = 8;
        t->c = 0;
        break;
    }
}
#endif
