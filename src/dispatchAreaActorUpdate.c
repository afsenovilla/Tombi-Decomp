// FUNC 80045580 128 MAIN0
// MATCHING 80045580 128
// Ported from psx_tomba (actor1.c, dispatchAreaActorUpdate); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "game.h"


/* Runs the current area's player contact handler for category 2 type 7. */
void dispatchAreaActorUpdate(void)
{
    switch (GAME.selectedArea) {
    case AREA00_VILLAGEOFALLBEGINNINGS:
        playerContactCat2Type07();
        break;
    case AREA04_HAUNTEDMANSION:
        func_8011F134();
        break;
    case AREA10_DEEPJUNGLE:
        func_8012095C();
        break;
    }
}
