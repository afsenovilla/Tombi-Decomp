// FUNC 800459d8 60 MAIN0
// MATCHING 800459d8 60
#include "gamestate.h"
void playerContactCat4Type04(void);
void func_8011FE08(void);

/* Runs the player contact handler of category 4 type 4: AREA00's own one or the loaded area's. */
void dispatchAreaActorDraw1(void)
{
    if (GAME.selectedArea == 0) playerContactCat4Type04();
    else func_8011FE08();
}
