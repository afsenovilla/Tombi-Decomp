// FUNC 8011f888 56 X014
// MATCHING 8011f888 56
#include "gamestate.h"
static int D_80125E50[8] = {
    199, 204, 209, 215, 220, 225, 230, 236,
};
extern void playSFX(int);

/* Plays the second sound of the attack of the room's Evil Pig. */
void evilPigPlayAttackSfxB(void)
{
    playSFX(D_80125E50[GAME.selectedSection]);
}
