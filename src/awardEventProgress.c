// FUNC 8005a7a0 264 MAIN0
// MATCHING 8005a7a0 264
// VERSION SLPS_01144 slps01144 8001C78C 256
#if defined(VERSION_SLPS_01144)
#include "globals.h"
extern unsigned char SCRIPT_FLAGS[];
extern void addPlayerAP(int);
extern void spawnEventTitle(int, int, int, int);
extern void printEventMessage(int, int);
extern void playSFX(int);
extern void spawnItemPickupObject(int);
extern void playJingle(int);
extern void MusicMute(void);

/* Gives the points for an event that starts (b = 0) or is cleared, with its title, message and sound.
 * Returns the event's flag. */
unsigned char awardEventProgress(int a, int b, int c)
{
    if (b == 0) {
        addPlayerAP(AP_TABLE[EVENT_STARTED_AP_TABLE[a]]);
        if (a != 10) {
            spawnEventTitle(a, 0, 0x3c, c);
            printEventMessage(a, 0);
            playSFX(0x2a);
            spawnItemPickupObject(0);
        }
    } else {
        addPlayerAP(AP_TABLE[EVENT_COMPLETE_AP_TABLE[a]]);
        if (a != 10) {
            spawnEventTitle(a, 1, 1, c);
            printEventMessage(a, 1);
            playJingle(2);
        }
    }
    return SCRIPT_FLAGS[a];
}
#else
#include "globals.h"
extern unsigned char SCRIPT_FLAGS[];
extern void addPlayerAP(int);
extern void spawnEventTitle(int, int, int, int);
extern void printEventMessage(int, int);
extern void playSFX(int);
extern void spawnItemPickupObject(int);
extern void playJingle(int);
extern void MusicMute(void);

/* Gives the points for an event that starts (b = 0) or is cleared, with its title, message and sound.
 * Returns the event's flag. */
unsigned char awardEventProgress(int a, int b, int c)
{
    if (b == 0) {
        addPlayerAP(AP_TABLE[EVENT_STARTED_AP_TABLE[a]]);
        if (a != 10) {
            spawnEventTitle(a, 0, 0x3c, c);
            printEventMessage(a, 0);
            playSFX(0x2a);
            spawnItemPickupObject(0);
        }
    } else {
        addPlayerAP(AP_TABLE[EVENT_COMPLETE_AP_TABLE[a]]);
        if (a != 10) {
            spawnEventTitle(a, 1, 1, c);
            printEventMessage(a, 1);
            playJingle(2);
            MusicMute();
        }
    }
    return SCRIPT_FLAGS[a];
}
#endif
