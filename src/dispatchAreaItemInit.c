// FUNC 8003e8d0 72 MAIN0
// MATCHING 8003e8d0 72
#define SKIP_ASM
#include "common.h"
#include "game.h"
void updateA00ItemObj(void);
void func_8011E154(void);

/* Runs the current area's item object handler (areas 0 and 4). */
void dispatchAreaItemInit(void)
{
    unsigned short v = GAME.selectedArea;
    if (v == AREA00_VILLAGEOFALLBEGINNINGS) {
        updateA00ItemObj();
    } else if (v == AREA04_HAUNTEDMANSION) {
        func_8011E154();
    }
}
