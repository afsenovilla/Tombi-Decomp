// FUNC 80045a14 60 MAIN0
// MATCHING 80045a14 60
#include "gamestate.h"
extern void weaponHitCat4Type02(void);
extern void func_8011FEC8(void);

/* Runs the weapon hit handler of category 4 type 2: AREA00's own one or the loaded area's. */
void dispatchAreaActorDraw2(void)
{
    if (GAME.selectedArea == 0) weaponHitCat4Type02();
    else func_8011FEC8();
}
