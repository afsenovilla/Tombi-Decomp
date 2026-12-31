// FUNC 8005a8a8 252 MAIN0
// MATCHING 8005a8a8 252
#include "globals.h"
extern unsigned char SCRIPT_FLAGS[];
extern unsigned char DAT_8009cda5;
extern int GAME;
extern void addPlayerAP(int);
extern void spawnEventTitle(int, int, int, int);
extern void printEventMessage(int, int);
extern void SfxPlay(int);
extern void spawnItemPickupObject(int);

/* Marks an event as started the first time, with its points, title, message and sound. Returns its flag. */
unsigned char setEventStarted(int p, int b, int c)
{
    if (SCRIPT_FLAGS[p] == 0) {
        if (p == 1) {
            if (GAME == 0) DAT_8009cda5++;
        } else {
            SCRIPT_FLAGS[p]++;
        }
        addPlayerAP(AP_TABLE[EVENT_STARTED_AP_TABLE[p]]);
        if (p != 10) {
            spawnEventTitle(p, 0, 0x3c, c);
            printEventMessage(p, 0);
            SfxPlay(0x2a);
            spawnItemPickupObject(0);
        }
    }
    return SCRIPT_FLAGS[p];
}
