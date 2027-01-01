// FUNC 8011f5fc 72 X010
// MATCHING 8011f5fc 72
#include "TOBJ.H"

/* Starts the jump of area 10 in which the player attacks (step 0x41, or 0x3F from other steps); from step 10
 * goes back to step 4. Nothing calls it. */
void playerSetStep41(TObj *o)
{
    if (o->step == 4 || o->step == 0x41) {
        o->step = 0x41;
    } else if (o->step == 10) {
        o->step = 4;
        o->state = 3;
    } else {
        o->step = 0x3f;
    }
}
