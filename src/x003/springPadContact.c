// FUNC 8011fd20 232 X003
// MATCHING 8011fd20 232
#include "spad.h"
#include "TOBJ.H"
extern short objectBoxOverlapSide(TObj *, TObj *);
extern void startPadVibration(int, int, int, int);

/* The player lands on a spring pad, which throws them up. */
void springPadContact(TObj *p, TObj *o)
{
    o->b69 = 0;
    if (p->active == 2)
        return;
    if (p->b9e != 0)
        return;
    if (objectBoxOverlapSide(p, o) != 3)
        return;
    if (SPAD.b1a4 != 0)
        return;
    startPadVibration(0, 0, 0xff, 4);
    o->b69 = 1;
    p->step = 0x33;
    p->b04 = 1;
    p->state = 1;
    p->timer = 0x14;
    if (o->subtype == 0) {
        p->velX = 0x200;
        p->velY = -0x600;
    } else {
        p->velX = 0x180;
        p->velY = -0x980;
    }
    SPAD.s19e = 0;
}
