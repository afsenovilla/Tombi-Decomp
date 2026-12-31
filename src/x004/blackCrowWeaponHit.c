// FUNC 8011f844 308 X004
// MATCHING 8011f844 308
#include "spad.h"

/* `goto after` lands after the spawn call: the label ends CSE's view, so `one` stays in s2 there (no nor fold);
   the duplicated calls cross-jump into one jal. */
#include "TOBJ.H"
extern short boxesOverlapSigned(TObj *, TObj *);
extern short resolveHitResultD(TObj *, TObj *);
extern void cloneItemPickupObject(TObj *);
extern void awardAPByArea(int, int, int, int);

/* Handles a weapon hitting the black crow: hit, item, points or defeat. */
void blackCrowWeaponHit(TObj *a, TObj *o)
{
    short r;
    int one;
    unsigned short t;

    if (boxesOverlapSigned(a, o) == -1) return;
    one = 1;
    r = resolveHitResultD(a, o);
    if (r != 0) {
        if (r == one) {
            if (a->type == 6 && (o->w98 -= 2) <= 0) {
                o->w98 = 0;
                awardAPByArea(500, o->a.p.whole, o->y.p.whole, o->b.p.whole);
                goto after;
            }
            o->active = 3;
            o->animFrame = one - (a->animFrame & 1);
            if (o->b04 != 2)
                cloneItemPickupObject(o);
            o->b04 = 2;
            o->step = 0;
            o->state = 0;
        } else {
            awardAPByArea(500, o->a.p.whole, o->y.p.whole, o->b.p.whole);
        after:
            o->active = 2;
            t = a->animFrame;
            o->b04 = 2;
            o->step = 2;
            o->state = 0;
            o->animFrame = one - (t & 1);
        }
    }
    SPAD.s19e = 0;
}
