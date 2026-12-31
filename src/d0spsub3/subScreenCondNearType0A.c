// FUNC 800ee838 276 D0SPSUB3
// MATCHING 800ee838 276
#include "TOBJ.H"
extern TObj PLAYER;
extern short LIST_COUNTER;
extern unsigned short CAT2_OBJECT_COUNT_SAVED;
extern TObj **CAT2_OBJECT_LIST_SAVED;

/* Item condition: the player is near an object of type 0xA. */
int subScreenCondNearType0A(void)
{
    TObj **list = CAT2_OBJECT_LIST_SAVED;
    TObj *o;
    TObj *pl = &PLAYER;
    for (LIST_COUNTER = CAT2_OBJECT_COUNT_SAVED; LIST_COUNTER != 0;) {
        o = *list;
        LIST_COUNTER--;
        list++;
        if (o->active & 1) {
            if (o->type == 0xA) {
                if (!(o->subtype & 0x80)
                    && (unsigned short)(pl->d->p.whole - o->d->p.whole + 0x2D) < 0x5B
                    && (unsigned short)(pl->h->p.whole - o->h->p.whole + 0x60) < 0xC1
                    && (unsigned short)(pl->y.p.whole - o->y.p.whole + 0x40) < 0x81)
                    return 1;
            }
        }
    }
    return 0;
}
