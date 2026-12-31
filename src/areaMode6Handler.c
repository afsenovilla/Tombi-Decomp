// FUNC 8001baf4 484 MAIN0
// MATCHING 8001baf4 484
#include "gv6.h"
#include "gamestate.h"
extern unsigned char HUD_STATE;
extern volatile unsigned short PAD_PRESSED_PREV;

extern unsigned char DISPLAY_BUFFER_0_BG_R, DISPLAY_BUFFER_0_BG_G, DISPLAY_BUFFER_0_BG_B;
extern unsigned char DISPLAY_BUFFER_1_BG_R, DISPLAY_BUFFER_1_BG_G, DISPLAY_BUFFER_1_BG_B;
void InitSubsystems(void);
void initHud(void);
void initPlayerAtSpawn(void);
void initSectionCamera(void);
void spawnSectionUnlayeredObjects(void);
void initHudState(void);
void startAreaBgm(void);
unsigned char *allocObjectLayer7(void);
void areaMode6Tick(void);
extern unsigned char *TASK_C;
#define G TASK_C
/* Area task, mode 6: sets the area up on its first call, then runs areaMode6Tick every frame. */
void cutsceneAreaHandler(void)
{
    unsigned char *e;
    volatile unsigned short *k;
    unsigned short t;
    char pad[8];
    switch (*(unsigned short *)(G + 0x4e)) {
    case 0:
        InitSubsystems();
        initHud();
        initPlayerAtSpawn();
        initSectionCamera();
        spawnSectionUnlayeredObjects();
        initHudState();
        HUD_STATE = 0;
        *(unsigned char *)0x1F8001CF = 1;
        if (GAME.keepBgm != 1) startAreaBgm();
        (*(unsigned short *)(G + 0x4e))++;
        e = allocObjectLayer7();
        if (e != 0) {
            e[0] = 1;
            e[2] = 0xd;
            e[3] = 0;
            *(short *)(e + 0x12) = 0;
            *(short *)(e + 0x16) = 0;
            *(short *)(e + 0x1a) = 0;
        }
        PAD_PRESSED_PREV = 0;
        t = PAD_PRESSED_PREV;
        *(unsigned short *)0x1F8001FC = 0;
        *(volatile unsigned short *)&GV6.s70 = t;
        break;
    case 1:
#ifdef PORT2
        { extern int port_play_time_tick(void); if (port_play_time_tick()) ((int*)&GAME.totalTimePlayed)[0]++; }
#else
        ((int*)&GAME.totalTimePlayed)[0]++;
#endif
        areaMode6Tick();
        if (*(unsigned char *)0x1F8001C2 != 0) {
            k = &GV6.s70;
            if ((*k & 8) && (*k & 0x800)) *(unsigned short *)(G + 0x4e) = 3;
        }
        break;
    case 2:
    case 3:
        DISPLAY_BUFFER_0_BG_R = 0;
        DISPLAY_BUFFER_0_BG_G = 0;
        DISPLAY_BUFFER_0_BG_B = 0;
        DISPLAY_BUFFER_1_BG_R = 0;
        DISPLAY_BUFFER_1_BG_G = 0;
        DISPLAY_BUFFER_1_BG_B = 0;
        *(unsigned short *)(G + 0x4c) = 8;
        *(unsigned short *)(G + 0x4e) = 0;
        break;
    }
}
