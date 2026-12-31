// FUNC 800fde30 48 I0NFO2
// MATCHING 800fde30 48
#include "TOBJ.H"
extern void FUN_8001fec0(TObj *o); /* AnimAdvance */

/* Animates the object of the scene. No caller found. */
void npcSet10AnimStep(TObj *o)
{
    if (o->step == 0) FUN_8001fec0(o);
}
