// FUNC 800fd9ec 32 I0NFO2
// MATCHING 800fd9ec 32
#include "TOBJ.H"

/* Empty scene step: goes back to choosing the next one. */
void resetStepAtState0_800FD9EC(TObj *o)
{
    if (o->state == 0) {
        o->step = 0;
        o->state = 0;
    }
}
