// FUNC 8005a9a4 188 MAIN0
// MATCHING 8005a9a4 188
// VERSION SLPS_01144 slps01144 8001C988 180
#if defined(VERSION_SLPS_01144)
#include "globals.h"
extern unsigned char SCRIPT_FLAGS[];
extern void addPlayerAP(int a);
extern void spawnEventTitle(int a, int b, int c, int d);
extern void printEventMessage(int a, int b);
extern void playJingle(int a);
extern void MusicMute(void);

/* Marks an event as cleared the first time, with its points, title, message and tune. Returns its flag. */
int func_8001C988(int i, int arg)
{
    int t;
    if (SCRIPT_FLAGS[i] != 0xff) {
        t = EVENT_COMPLETE_AP_TABLE[i];
        SCRIPT_FLAGS[i] = 0xff;
        addPlayerAP(((int *)(EVENT_COMPLETE_AP_TABLE - 0xe8))[t]); /* table at 0x80080504: written as symbol + offset so that it is not moved before the sb */
        if (i != 10) {
            spawnEventTitle(i, 1, 1, arg);
            printEventMessage(i, 1);
            playJingle(2);
        }
    }
    return SCRIPT_FLAGS[i];
}
#else
#include "globals.h"
extern unsigned char SCRIPT_FLAGS[];
extern void addPlayerAP(int a);
extern void spawnEventTitle(int a, int b, int c, int d);
extern void printEventMessage(int a, int b);
extern void playJingle(int a);
extern void MusicMute(void);

/* Marks an event as cleared the first time, with its points, title, message and tune. Returns its flag. */
int setEventComplete(int i, int arg)
{
    int t;
    if (SCRIPT_FLAGS[i] != 0xff) {
        t = EVENT_COMPLETE_AP_TABLE[i];
        SCRIPT_FLAGS[i] = 0xff;
        addPlayerAP(((int *)(EVENT_COMPLETE_AP_TABLE - 0xe8))[t]); /* table at 0x80080504: written as symbol + offset so that it is not moved before the sb */
        if (i != 10) {
            spawnEventTitle(i, 1, 1, arg);
            printEventMessage(i, 1);
            playJingle(2);
            MusicMute();
        }
    }
    return SCRIPT_FLAGS[i];
}
#endif
