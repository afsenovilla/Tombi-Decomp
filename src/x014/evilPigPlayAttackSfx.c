// FUNC 8011f850 56 X014
// MATCHING 8011f850 56
#include "gamestate.h"
#if defined(VERSION_SLPS_01144)  /* JP: other sound ids, the retail table at its JP address */
extern int D_80123078[];
#define D_80125E30 D_80123078
#elif defined(VERSION_SCUS_94236)  /* USA: sound ids one higher; the retail table at its USA address */
extern int D_80125194[];
#define D_80125E30 D_80125194
#elif defined(VERSION_SCES_01331_R0)  /* PAL Rev 0: the PAL pointers are other addresses; the retail table at its Rev 0 address */
extern int D_801258B4[];
#define D_80125E30 D_801258B4
#else
static int D_80125E30[8] = {
    198, 203, 208, 214, 219, 224, 229, 235,
};
#endif
extern void FUN_8001e4f0(int);

/* Plays the first sound of the attack of the room's Evil Pig. */
void evilPigPlayAttackSfx(void)
{
    FUN_8001e4f0(D_80125E30[GAME.selectedSection]);
}
