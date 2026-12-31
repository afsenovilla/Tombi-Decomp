// FUNC 800fda0c 32 I0NFO2
// MATCHING 800fda0c 32
#include "TOBJ.H"

/* Empty scene step: goes back to choosing the next one (second copy). */
void resetStepAtState0_800FDA0C(TObj *o)
{
    if (o->state == 0) {
        o->step = 0;
        o->state = 0;
    }
}
