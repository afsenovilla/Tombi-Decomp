// FUNC 8001bcd8 324 MAIN0
// MATCHING 8001bcd8 324
#include "globals.h"
extern short FRAME_BUFFER_INDEX, DRAW_FROZEN;
extern unsigned short TICK_COUNT;
extern unsigned int NEXT_PRIM;
extern void updatePauseMenu(void), updateAreaScreenEffect(void), updateMainObjects(void), updateObjectsUnlayered(void), FUN_800ec26c(void);
extern void updateInventoryOverlay(void), callAreaModelLinkHook(void), updateObjectsLayer8(void), updateObjectsLayer7(void);
extern void resetDrawLists(void), drawGameplayScene(void), updateSound(void);

/* One frame of area mode 6: pause menu, objects, area models, drawing and sound. */
void areaMode6Tick(void)
{
    NEXT_PRIM = (unsigned int)(LOAD_BUFFER_ALT + FRAME_BUFFER_INDEX * 0xc000) & 0xffffff;
    updatePauseMenu();
    if (DRAW_FROZEN == 0) {
        TICK_COUNT = TICK_COUNT + 1;
        updateAreaScreenEffect();
        if (DRAW_FROZEN == 0) {
            updateMainObjects();
            updateObjectsUnlayered();
            FUN_800ec26c();
        }
    }
    if (DRAW_FROZEN != 1)
        updateInventoryOverlay();
    if (DRAW_FROZEN == 0) {
        callAreaModelLinkHook();
        updateObjectsLayer8();
        if (DRAW_FROZEN == 0)
            updateObjectsLayer7();
    }
    if (DRAW_FROZEN != 2)
        drawGameplayScene();
    else
        resetDrawLists();
    updateSound();
}
