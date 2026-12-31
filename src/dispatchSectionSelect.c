// FUNC 8002ab80 60 MAIN0
// MATCHING 8002ab80 60
#include "gamestate.h"
extern void func_800E9040(void);
extern void func_8011611C(void);

/* Runs the overlay's section step: section 0's or the others'. */
void dispatchSectionSelect(void)
{
    if (GAME.selectedSection == 0) {
        func_800E9040();
    } else {
        func_8011611C();
    }
}
