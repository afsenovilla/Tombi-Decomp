// FUNC 8001c688 400 MAIN0
// MATCHING 8001c688 400
// VERSION SLPS_01144 slps01144 8001C054 288
// Ported from psx_tomba (gamestate.c, gameEndScreenState); MIT licence of the original project.
#if defined(VERSION_SLPS_01144)
typedef struct { char p0[0x48]; short w48, w4a, w4c, w4e, w50, w52, w54, w56, w58, w5a, w5c, w5e; } Tsk;
extern Tsk *D_1F8001D4;
#define TASK_C D_1F8001D4
extern char D_80010270[];
extern void stopBgm(int);
extern void func_8001F2D0();
extern void func_8001DAF0(void);
extern void drawDebugText(int, int, int, char *);
extern void func_80018A6C_slps01144(void);
extern void setTask(void (*)(void));

/* Game state 2: loads the G0OVER overlay and runs its final screen for 240 frames (it can be skipped), stops the
 * music and restarts. No code of the game that selects this state has been found. */
void func_8001C054(void)
{
    Tsk *t = TASK_C;
    switch ((unsigned short)t->w4c) {
    case 0:
        t->w5c = 600;
        t->w4c++;
        break;
    case 1: {
        Tsk *t2;
        short val;
        drawDebugText(96, 96, 0, D_80010270);
        t2 = TASK_C;
        val = --t2->w5c;
        if (val == -1) {
            t2->w4c++;
        } else if (val == 60) {
            stopBgm(1);
        }
        func_8001DAF0();
        break; }
    case 2: {
        Tsk *t3;
        func_8001F2D0();
        t3 = TASK_C;
        *(char *)0x1F8001D0 = 0;
        t3->w48 = 0;
        t3->w4a = 0;
        t3->w4c = 0;
        t3->w4e = 0;
        setTask(func_80018A6C_slps01144);
        break; }
    }
}
#else
#define SKIP_ASM
#include "common.h"
#include "game.h"

/* Game state 2: loads the G0OVER overlay and runs its final screen for 240 frames (it can be skipped), stops the
 * music and restarts. No code of the game that selects this state has been found. */
void gameEndScreenState(void)
{
    Task* task = TASK_C;

    switch ((u_short)task->state2) {
    case 0:
        task->countdown = 0xF0;
        task->step.value = 0;
        *(u8*)0x1F8001CE = 0;
        task->state2++;
        queueSystemLoadList(0x5D, 1);
        break;
    case 1:
        if (*(u8*)0x1F8001CE == 0) break;
        task->state2++;
        break;
    case 2:
    {
        Task* t2;
        s16 val;
        func_800E8B08();
        t2 = (*(Task**)(&SCRATCHPAD + 0x1D4));
        val = --t2->countdown;
        if (val == -1) {
            t2->state2++;
        } else {
            if (val >= 0x3D) {
                if (*(u16*)0x1F8001FC & 0x6008) {
                    t2->countdown = 0x3C;
                }
            }
            if ((s16)CURRENT_TASK->countdown == 0x3C) {
                stopBgm(1);
            }
        }
        updateSound();
        break;
    }
    case 3:
    {
        Task* t;
        SoundStopAll();
        t = TASK_C;
        *(char*)0x1F8001D0 = 0;
        t->state0 = 1;
        t->state1 = 0;
        t->state2 = 0;
        t->step.value = 0;
        setTask(&titleSequenceTask);
        break;
    }
    }
}
#endif
