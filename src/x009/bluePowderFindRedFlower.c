// FUNC 8011a6a0 320 X009
// MATCHING 8011a6a0 320
#include "spad.h"
#include "TOBJ.H"
extern short LIST_COUNTER;
extern TObj PLAYER;

/* Looks for a red flower near the player who uses the blue powder. */
int bluePowderFindRedFlower(TObj *o)
{
    TObj **list = (*(TObj ***)&SPAD.p260);
    TObj *pl = &PLAYER;
    TObj *n;

    if ((LIST_COUNTER = SPAD.s250) == 0)
        goto out;
loop:
    {
        n = *list++;
        LIST_COUNTER--;
        if (!(n->active & 1))
            goto next;
        if (n->type != 0xa)
            goto next;
        if (n->subtype & 0x80)
            goto next;
        if ((unsigned short)(pl->d->p.whole - n->d->p.whole + 0x2d) >= 0x5b)
            goto next;
        if ((unsigned short)(pl->h->p.whole - n->h->p.whole + 0x60) >= 0xc1)
            goto next;
        if ((unsigned short)(pl->y.p.whole - n->y.p.whole + 0x40) >= 0x81)
            goto next;
        o->a.p.whole = n->a.p.whole;
        o->y.p.whole = n->y.p.whole - 0x10;
        o->b.p.whole = n->b.p.whole;
        o->d90 = (int)n;
        return 1;
    }
next:
    if (LIST_COUNTER != 0)
        goto loop;
out:
    return 0;
}
