// FUNC 8001b680 332 MAIN0
// MATCHING 8001b680 332
// VERSION SLPS_01144 slps01144 8001B3EC 304
#if defined(VERSION_SLPS_01144)
#include "globals.h"
extern short FRAME_BUFFER_INDEX, DRAW_FROZEN;
extern unsigned short TICK_COUNT;
extern unsigned int NEXT_PRIM;
extern void FUN_8001ca58(void), updateAreaScreenEffect(void), FUN_8001d36c(void), updateObjectsUnlayered(void), FUN_800ec5e8(void);
extern void tickAreaScript(void);
extern void updateInventoryOverlay(void), FUN_800ebc30(void), updateObjectsLayer8(void), updateObjectsLayer7(void);
extern void resetDrawLists(void), drawGameplayScene(void), FUN_8001dbdc(void);

/* One frame of area mode 4: pause menu, script, objects, drawing and sound. */
void func_8001B3EC(void)
{
    NEXT_PRIM = (unsigned int)(LOAD_BUFFER_ALT + FRAME_BUFFER_INDEX * 0xc000) & 0xffffff;
    FUN_8001ca58();
    if (DRAW_FROZEN == 0) {
        TICK_COUNT = TICK_COUNT + 1;
        updateAreaScreenEffect();
        if (DRAW_FROZEN == 0) {
            tickAreaScript();
            FUN_8001d36c();
            updateObjectsUnlayered();
            FUN_800ec5e8();
        }
    }
    if (DRAW_FROZEN != 1)
        updateInventoryOverlay();
    if (DRAW_FROZEN == 0) {
        updateObjectsLayer8();
        updateObjectsLayer7();
    }
    if (DRAW_FROZEN != 2)
        drawGameplayScene();
    else
        resetDrawLists();
    FUN_8001dbdc();
}
#else
#include "globals.h"
extern short FRAME_BUFFER_INDEX, DRAW_FROZEN;
extern unsigned short TICK_COUNT;
extern unsigned int NEXT_PRIM;
extern void FUN_8001ca58(void), updateAreaScreenEffect(void), FUN_8001d36c(void), updateObjectsUnlayered(void), FUN_800ec5e8(void);
extern void tickAreaScript(void);
extern void updateInventoryOverlay(void), FUN_800ebc30(void), updateObjectsLayer8(void), updateObjectsLayer7(void);
extern void resetDrawLists(void), drawGameplayScene(void), FUN_8001dbdc(void);

/* One frame of area mode 4: pause menu, script, objects, drawing and sound. */
void areaMode4Tick(void)
{
    NEXT_PRIM = (unsigned int)(LOAD_BUFFER_ALT + FRAME_BUFFER_INDEX * 0xc000) & 0xffffff;
    FUN_8001ca58();
    if (DRAW_FROZEN == 0) {
        TICK_COUNT = TICK_COUNT + 1;
        updateAreaScreenEffect();
        if (DRAW_FROZEN == 0) {
            tickAreaScript();
            FUN_8001d36c();
            updateObjectsUnlayered();
            FUN_800ec5e8();
        }
    }
    if (DRAW_FROZEN != 1)
        updateInventoryOverlay();
    if (DRAW_FROZEN == 0) {
        updateObjectsLayer8();
        if (DRAW_FROZEN == 0) {
            FUN_800ebc30();
            updateObjectsLayer7();
        }
    }
    if (DRAW_FROZEN != 2)
        drawGameplayScene();
    else
        resetDrawLists();
    FUN_8001dbdc();
}
#endif
