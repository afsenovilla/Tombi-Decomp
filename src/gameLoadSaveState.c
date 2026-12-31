// FUNC 80019b0c 480 MAIN0
// MATCHING 80019b0c 480
// VERSION SLPS_01144 slps01144 80019824 460
#if defined(VERSION_SLPS_01144)
#include "globals.h"
typedef struct { char pad[0x48]; unsigned short w48, w4a, w4c, w4e; } S1d4;
extern S1d4 *TASK_C;
extern unsigned char LOAD_COMPLETE_SYM;
extern unsigned char IN_GAME;
extern short FRAME_BUFFER_INDEX;
extern int NEXT_PRIM;
extern short DAT_800a45ea;
extern unsigned char GAME_AREA_TRANSITION;
extern unsigned char GAME_KEEP_BGM;
extern void FUN_8004dd8c(void);
extern void FUN_8005f060(int);
extern void stopPadVibration(void);
extern void loadSoundSet(int);
extern void queueSystemLoadList(int, int);
extern void clearMenuParams(void);
extern void startBgmTrack(int);
extern int FUN_800e9888(void);
extern void FUN_800ea37c(void);
extern void FUN_8001dbdc(void);
extern void FUN_8001f110(int);
extern void setTask(void (*)(void));

/* Game task step for Continue: loads the memory card screen and runs it until a game is loaded or
 * cancelled. */
void func_80019824(void)
{
    int r;
    switch (TASK_C->w4a) {
    case 0:
        FUN_8005f060(0);
        LOAD_COMPLETE_SYM = 0;
        loadSoundSet(5);
        TASK_C->w4a++;
        break;
    case 1:
        if (LOAD_COMPLETE_SYM == 0)
            break;
        clearMenuParams();
        DAT_800a45ea = 5;
        startBgmTrack(0);
        FUN_8005f060(1);
        TASK_C->w4a++;
        break;
    case 2:
        NEXT_PRIM = (int)(LOAD_BUFFER_ALT + FRAME_BUFFER_INDEX * 0xc000) & 0xffffff;
        r = FUN_800e9888();
        if (r == 1)
            TASK_C->w4a++;
        else if (r == -1)
            TASK_C->w4a = 4;
        FUN_800ea37c();
        FUN_8001dbdc();
        break;
    case 3:
        GAME_AREA_TRANSITION = 0;
        GAME_KEEP_BGM = 0;
        FUN_8001f110(0);
        TASK_C->w48 = 1;
        TASK_C->w4a = 1;
        TASK_C->w4c = 0;
        TASK_C->w4e = 0;
        break;
    case 4:
        FUN_8001f110(0);
        IN_GAME = 0;
        TASK_C->w48 = 1;
        TASK_C->w4a = 0;
        TASK_C->w4c = 0;
        TASK_C->w4e = 0;
        setTask(FUN_8004dd8c);
        break;
    }
}
#else
#include "globals.h"
typedef struct { char pad[0x48]; unsigned short w48, w4a, w4c, w4e; } S1d4;
extern S1d4 *TASK_C;
extern unsigned char LOAD_COMPLETE_SYM;
extern unsigned char IN_GAME;
extern short FRAME_BUFFER_INDEX;
extern int NEXT_PRIM;
extern short DAT_800a45ea;
extern unsigned char GAME_AREA_TRANSITION;
extern unsigned char GAME_KEEP_BGM;
extern void FUN_8004dd8c(void);
extern void FUN_8005f060(int);
extern void stopPadVibration(void);
extern void loadSoundSet(int);
extern void queueSystemLoadList(int, int);
extern void clearMenuParams(void);
extern void startBgmTrack(int);
extern int FUN_800e9888(void);
extern void FUN_800ea37c(void);
extern void FUN_8001dbdc(void);
extern void FUN_8001f110(int);
extern void setTask(void (*)(void));

/* Game task step for Continue: loads the memory card screen and runs it until a game is loaded or
 * cancelled. */
void gameLoadSaveState(void)
{
    int r;
    switch (TASK_C->w4a) {
    case 0:
        FUN_8005f060(0);
        stopPadVibration();
        LOAD_COMPLETE_SYM = 0;
        loadSoundSet(3);
        queueSystemLoadList(5, 1);
        TASK_C->w4a++;
        break;
    case 1:
        if (LOAD_COMPLETE_SYM == 0)
            break;
        clearMenuParams();
        DAT_800a45ea = 5;
        startBgmTrack(0);
        FUN_8005f060(1);
        TASK_C->w4a++;
        break;
    case 2:
        NEXT_PRIM = (int)(LOAD_BUFFER_ALT + FRAME_BUFFER_INDEX * 0xc000) & 0xffffff;
        r = FUN_800e9888();
        if (r == 1)
            TASK_C->w4a++;
        else if (r == -1)
            TASK_C->w4a = 4;
        FUN_800ea37c();
        FUN_8001dbdc();
        break;
    case 3:
        GAME_AREA_TRANSITION = 0;
        GAME_KEEP_BGM = 0;
        FUN_8001f110(0);
        TASK_C->w48 = 1;
        TASK_C->w4a = 1;
        TASK_C->w4c = 0;
        TASK_C->w4e = 0;
        break;
    case 4:
        FUN_8001f110(0);
        IN_GAME = 0;
        TASK_C->w48 = 1;
        TASK_C->w4a = 0;
        TASK_C->w4c = 0;
        TASK_C->w4e = 0;
        setTask(FUN_8004dd8c);
        break;
    }
}
#endif
