// FUNC 800198b4 340 MAIN0
// MATCHING 800198b4 340
// VERSION SLPS_01144 slps01144 80019608 320
// VERSION BETA_980203 beta980203 8001A004 332
#if defined(VERSION_SLPS_01144)
#include "spad.h"
extern unsigned char DISPLAY_BUFFER_0_BG_R, DISPLAY_BUFFER_0_BG_G, DISPLAY_BUFFER_0_BG_B;
extern unsigned char DISPLAY_BUFFER_1_BG_R, DISPLAY_BUFFER_1_BG_G, DISPLAY_BUFFER_1_BG_B;
extern int LOADING_SCREEN_STATE;
extern unsigned short AREA_VARIANT;
void initLighting(void *p);
void updatePadInput(void);
void gameInitState(void);
void gameStateDispatcher(void);
void gameLoadSaveState(void);
void ThreadWaitFrames(int n);

/* Main task of a game: starts it, loads a save or plays, one step per frame. */
void func_80019608(void)
{
    unsigned char *p = *(unsigned char **)0x1F8001D4;
    *(unsigned char *)0x1F8001D1 = 0;
    *(unsigned char *)0x1F8001D0 = 1;
    *(short *)(p + 0x48) = 0;
    *(short *)(p + 0x4a) = 0;
    *(short *)(p + 0x4c) = 0;
    *(short *)(p + 0x4e) = 0;
    p[0x6a] = 0;
    DISPLAY_BUFFER_0_BG_R = 0;
    DISPLAY_BUFFER_0_BG_G = 0;
    DISPLAY_BUFFER_0_BG_B = 0;
    DISPLAY_BUFFER_1_BG_R = 0;
    DISPLAY_BUFFER_1_BG_G = 0;
    DISPLAY_BUFFER_1_BG_B = 0;
    *(short *)0x1F8001DC = -1;
    *(short *)0x1F8001DE = 0;
    LOADING_SCREEN_STATE = 0;
    *(unsigned char *)0x1F8001CE = 0;
    AREA_VARIANT = 0;
    for (;;) {
        updatePadInput();
        switch (*(unsigned short *)(*(unsigned char **)0x1F8001D4 + 0x48)) {
        case 0: gameInitState(); break;
        case 1: gameStateDispatcher(); break;
        case 2: gameLoadSaveState(); break;
        }
        ThreadWaitFrames(1);
    }
}
#elif defined(VERSION_BETA_980203)
// Beta version of PAL main0 800198B4 (gameMainTask.c): SCUS_94236 C of src/gameMainTask.c (gameMainTask, twin score 0.884), edited (tools/jp_autofix.py edits) [-O2 -G0] (tools/demo_sweep.py)
#include "spad.h"
extern unsigned char DISPLAY_BUFFER_0_BG_R, DISPLAY_BUFFER_0_BG_G, DISPLAY_BUFFER_0_BG_B;
extern unsigned char DISPLAY_BUFFER_1_BG_R, DISPLAY_BUFFER_1_BG_G, DISPLAY_BUFFER_1_BG_B;
extern int LOADING_SCREEN_STATE;
extern unsigned short AREA_VARIANT;
void initLighting(void *p);
void updatePadInput(void);
void gameInitState(void);
void gameStateDispatcher(void);
void gameLoadSaveState(void);
void ThreadWaitFrames(int n);

/* Main task of a game: starts it, loads a save or plays, one step per frame. */
void gameMainTask(void)
{
    unsigned char *p = *(unsigned char **)0x1F8001D4;
    *(unsigned char *)0x1F8001D1 = 0;
    *(unsigned char *)0x1F8001D0 = 1;
    *(short *)(p + 0x48) = 0;
    *(short *)(p + 0x4a) = 0;
    *(short *)(p + 0x4c) = 0;
    *(short *)(p + 0x4e) = 0;
    p[0x6a] = 0;
    DISPLAY_BUFFER_0_BG_R = 0;
    DISPLAY_BUFFER_0_BG_G = 0;
    DISPLAY_BUFFER_0_BG_B = 0;
    DISPLAY_BUFFER_1_BG_R = 0;
    DISPLAY_BUFFER_1_BG_G = 0;
    DISPLAY_BUFFER_1_BG_B = 0;
    *(short *)0x1F8001DC = -1;
    *(short *)0x1F8001DE = 0;
    LOADING_SCREEN_STATE = 0;
    *(unsigned char *)0x1F8001CE = 0;
    AREA_VARIANT = 0;
    initLighting(((unsigned char*)&SPAD.b118));
    for (;;) {
        updatePadInput();
        switch (*(unsigned short *)(*(unsigned char **)0x1F8001D4 + 0x48)) {
        case 0: gameInitState(); break;
    *(short *)0x1F8001FC = 0;
        case 1: gameStateDispatcher(); break;
        case 2: gameLoadSaveState(); break;
        }
        ThreadWaitFrames(1);
    }
}
#else
#include "spad.h"
extern unsigned char DISPLAY_BUFFER_0_BG_R, DISPLAY_BUFFER_0_BG_G, DISPLAY_BUFFER_0_BG_B;
extern unsigned char DISPLAY_BUFFER_1_BG_R, DISPLAY_BUFFER_1_BG_G, DISPLAY_BUFFER_1_BG_B;
extern int LOADING_SCREEN_STATE;
extern unsigned short AREA_VARIANT;
void initLighting(void *p);
void updatePadInput(void);
void gameInitState(void);
void gameStateDispatcher(void);
void gameLoadSaveState(void);
void ThreadWaitFrames(int n);

/* Main task of a game: starts it, loads a save or plays, one step per frame. */
void gameMainTask(void)
{
    unsigned char *p = *(unsigned char **)0x1F8001D4;
    *(unsigned char *)0x1F8001D1 = 0;
    *(unsigned char *)0x1F8001D0 = 1;
    *(short *)(p + 0x48) = 0;
    *(short *)(p + 0x4a) = 0;
    *(short *)(p + 0x4c) = 0;
    *(short *)(p + 0x4e) = 0;
    p[0x6a] = 0;
    DISPLAY_BUFFER_0_BG_R = 0;
    DISPLAY_BUFFER_0_BG_G = 0;
    DISPLAY_BUFFER_0_BG_B = 0;
    DISPLAY_BUFFER_1_BG_R = 0;
    DISPLAY_BUFFER_1_BG_G = 0;
    DISPLAY_BUFFER_1_BG_B = 0;
    *(short *)0x1F8001DC = -1;
    *(short *)0x1F8001DE = 0;
    LOADING_SCREEN_STATE = 0;
    *(unsigned char *)0x1F8001CE = 0;
    AREA_VARIANT = 0;
    initLighting(((unsigned char*)&SPAD.b118));
    *(short *)0x1F8001FC = 0;
    for (;;) {
        updatePadInput();
        switch (*(unsigned short *)(*(unsigned char **)0x1F8001D4 + 0x48)) {
        case 0: gameInitState(); break;
        case 1: gameStateDispatcher(); break;
        case 2: gameLoadSaveState(); break;
        }
        ThreadWaitFrames(1);
    }
}
#endif
