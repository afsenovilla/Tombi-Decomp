// FUNC 80129bb8 40 X004
// MATCHING 80129bb8 40
#include "TOBJ.H"

/* Goes to the next step when the player touches or talks to the object. */
void stepOnContact(TObj *o)
{
    if (o->b68) o->step++;
}
