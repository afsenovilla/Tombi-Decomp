// FUNC 8011df3c 80 X010
// MATCHING 8011df3c 80
#include "spad.h"
#include "TOBJ.H"

extern short boxesOverlapSigned(TObj *, TObj *);
extern void resolveHitResultA(TObj *, TObj *);

/* Solid collision of a weapon or thrown object with an object. */
void enemyHitResolveClear19e(TObj *o, TObj *e)
{
    if (boxesOverlapSigned(o, e) >= 0) {
        resolveHitResultA(o, e);
        SPAD.s19e = 0;
    }
}
