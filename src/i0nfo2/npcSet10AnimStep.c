// FUNC 800fde30 48 I0NFO2
// MATCHING 800fde30 48
#include "TOBJ.H"
extern void AnimAdvance(TObj *o);

/* Animates the object of the scene. No caller found. */
void npcSet10AnimStep(TObj *o)
{
    if (o->step == 0) AnimAdvance(o);
}
