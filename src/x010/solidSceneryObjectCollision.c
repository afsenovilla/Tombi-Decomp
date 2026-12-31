// FUNC 8011f5b4 72 X010
// MATCHING 8011f5b4 72
#include "TOBJ.H"
extern short boxesOverlapSide(TObj *, TObj *);
extern void resolveHitResultA(TObj *, TObj *);

/* Solid collision of a weapon or thrown object with solid scenery. */
void solidSceneryObjectCollision(TObj *a, TObj *b)
{
    if (boxesOverlapSide(a, b) >= 0) resolveHitResultA(a, b);
}
