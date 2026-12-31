// FUNC 8011cba0 124 X014
// MATCHING 8011cba0 124
#include "spad.h"
#include "TOBJ.H"

extern short boxesOverlapSigned(TObj *, TObj *);
extern int resolveHitResultD(TObj *, TObj *);
extern void spawnPoolType32At(int, int, int, int);

/* Handles a weapon hitting the shot of the Evil Pig of the flower forest. */
void flowerForestPigShotWeaponHit(TObj *o, TObj *e)
{
    if (boxesOverlapSigned(o, e) >= 0) {
        if (resolveHitResultD(o, e)) {
            e->active = 2;
            e->b04 = 2;
            e->step = 0;
            e->state = 0;
            spawnPoolType32At(0, e->a.p.whole, e->y.p.whole, e->b.p.whole);
        }
        SPAD.s19e = 0;
    }
}
