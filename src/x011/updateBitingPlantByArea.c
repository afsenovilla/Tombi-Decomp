// FUNC 80111ae0 96 X011
// MATCHING 80111ae0 96
#include "gamestate.h"
extern void updateA00BitingPlant(void);
extern void func_80123B94(void);
extern void func_80121BAC(void);

/* Runs the handler of the biting plant of the current area. */
void updateBitingPlantByArea(void)
{
    unsigned short m = GAME.selectedArea;
    if (m == 0) {
        updateA00BitingPlant();
    } else if (m == 4) {
        func_80123B94();
    } else if (m == 10) {
        func_80121BAC();
    }
}
