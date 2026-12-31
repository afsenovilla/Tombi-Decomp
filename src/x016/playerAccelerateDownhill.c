// FUNC 80110eec 240 X016
// MATCHING 80110eec 240
#include "TOBJ.H"

/* Speeds up the player who runs downhill. */
static __inline__ void inc(TObj *o, short w)
{
    if (w < -0x144) o->wb2 = w + 0x20;
    else if (w < -0x84) o->wb2 = w + 0x22;
    else if (w < 0) o->wb2 = w + 0x26;
    else if (w == 0) o->wb2 = 0x88;
    else if (w < 0x144) o->wb2 = w + 0x10;
    else if (w < 0x500) o->wb2 = w + 0x20;
    else o->wb2 = 0x500;
}

/* Slows down the player who runs downhill. */
static __inline__ void dec(TObj *o, short w)
{
    if (w >= 0x145) o->wb2 = w - 0x20;
    else if (w >= 0x85) o->wb2 = w - 0x22;
    else if (w > 0) o->wb2 = w - 0x26;
    else if (w == 0) o->wb2 = -0x88;
    else if (w >= -0x143) o->wb2 = w - 0x10;
    else if (w >= -0x4ff) o->wb2 = w - 0x20;
    else o->wb2 = -0x500;
}

/* Speeds the player up in the direction in which the floor slides. */
void playerAccelerateDownhill(TObj *o)
{
    switch (o->bbe & 1) {
    case 0:
        inc(o, o->wb2);
        break;
    case 1:
        dec(o, o->wb2);
        break;
    }
}
