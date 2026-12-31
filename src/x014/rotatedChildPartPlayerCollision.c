// FUNC 8011d370 136 X014
// MATCHING 8011d370 136
#include "TOBJ.H"
extern short pushObjectOutOfObjectBoxA(TObj *, TObj *);

/* Collision of the player with a turning part of the room, which moves them. */
void rotatedChildPartPlayerCollision(TObj *o, TObj *p)
{
    short r = pushObjectOutOfObjectBoxA(o, p);
    if (r != 0 && r == 1) {
        if (o->h->p.whole > p->h->p.whole) {
            o->bbe = 8;
            o->wb0 = 2;
        } else {
            o->bbe = 9;
            o->wb0 = -2;
        }
    }
}
