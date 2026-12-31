// FUNC 8005a8a8 252 MAIN0
// MATCHING 8005a8a8 252
#include "globals.h"
extern unsigned char SCRIPT_FLAGS[];
extern unsigned char DAT_8009cda5;
extern int GAME;
extern void FUN_80026a10(int); /* addPlayerAP */
extern void FUN_8005aa74(int, int, int, int); /* spawnEventTitle */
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
        FUN_80026a10(AP_TABLE[EVENT_STARTED_AP_TABLE[p]]);
        if (p != 10) {
            FUN_8005aa74(p, 0, 0x3c, c);
            printEventMessage(p, 0);
            SfxPlay(0x2a);
            spawnItemPickupObject(0);
        }
    }
    return SCRIPT_FLAGS[p];
}
