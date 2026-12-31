// FUNC 80117d80 132 X016
// MATCHING 80117d80 132
#include "player.h"
#include "TOBJ.H"
extern void clockTowerRestoredTalk(TObj *);

/* Runs the character of the Clock Tower. */
void stepClockTowerRestoredTalk(TObj *o)
{
    switch (o->step) {
    case 0:
        if (o->h->p.whole < (*(Fix16 **)&PLAYER.obj.h)->p.whole) {
            (*(Fix16 **)&PLAYER.obj.h)->p.whole = o->h->p.whole;
        }
        if (o->b68) {
            o->step = 1;
            o->state = 0;
        }
        break;
    case 1:
        clockTowerRestoredTalk(o);
        break;
    }
}
