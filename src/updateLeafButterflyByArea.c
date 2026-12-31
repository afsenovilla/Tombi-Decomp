// FUNC 80114890 64 X000
// MATCHING 80114890 64
// Game has addiu sp first, then lui/lhu; ours schedules lhu before the sp adjust.
#include "gamestate.h"
extern void fa(void);
extern void fb(void);

/* Runs the handler of the leaf butterfly of the current area. */
void updateLeafButterflyByArea(void)
{
    if (GAME.selectedArea == 1) fa();
    else fb();
}
