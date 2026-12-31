// FUNC 8011fa6c 104 X003
// MATCHING 8011fa6c 104
#include "gcd.h"
#include "TOBJ.H"

extern short boxesOverlapSigned(TObj *a, TObj *b);

/* Handles a weapon hitting the Koma pig of the first appearance. */
void komaPigIntroWeaponHit(TObj *o, TObj *p)
{
    if (boxesOverlapSigned(o, p) != -1) {
        if (GCD.bcdc3 != 0) {
            p->b04 = 3;
        } else {
            p->state = 2;
        }
        p->active = 2;
    }
}
