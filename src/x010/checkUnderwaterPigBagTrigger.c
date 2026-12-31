// FUNC 8012eb7c 36 X010
// MATCHING 8012eb7c 36
#include "gcd.h"
#include "TOBJ.H"

/* Starts the scene of the Evil Pig bag under the water if event 0x7B has not started. */
void checkUnderwaterPigBagTrigger(TObj *o)
{
    if (GCD.bce1f == 0) {
        o->step = 1;
        o->state = 0;
    }
}
