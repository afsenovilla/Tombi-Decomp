// FUNC 8004bb84 60 MAIN0
// MATCHING 8004bb84 60
#include "gamestate.h"
extern void playerGrabCat4Type02(void);
extern void func_8011FE38(void);

/* Runs the grab handler of category 4 type 2: AREA00's own one or the loaded area's. */
void dispatchAreaUnlayeredHandler(void)
{
    if (GAME.selectedArea == 0) {
        playerGrabCat4Type02();
    } else {
        func_8011FE38();
    }
}
