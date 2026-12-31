// FUNC 8011f508 300 X003
// MATCHING 8011f508 300
// VERSION SLPS_01144 x03 8011E4E0 272
#if defined(VERSION_SLPS_01144)
#include "spad.h"
#include "TOBJ.H"
extern void decreaseObjectTimer(TObj *, int);

/* The player is hurt by a shot of the winged pig. */
void func_8011E4E0(TObj *o, TObj *e)
{
    if (o->active & 2) return;
    if ((unsigned short)(o->d->p.whole - e->d->p.whole + 0x2d) >= 0x5b) return;
    if ((unsigned short)((o->h->p.whole - e->h->p.whole) + (e->box0 + o->box0)) > e->box1 + o->box1) return;
    if ((unsigned short)((o->y.p.whole - e->y.p.whole) + (e->box2 + o->box2)) > o->box3 + e->box3) return;
    {
        int ah, bh;
        o->active = 2;
        bh = e->h->p.whole;
        ah = o->h->p.whole;
        o->b04 = 2;
        o->step = 0;
        o->state = 0;
        o->animFrame = ah < bh;
    }
    decreaseObjectTimer(o, 2);
    SPAD.s19e = 0;
}
#else
#include "spad.h"
#include "TOBJ.H"
extern void decreaseObjectTimer(TObj *, int);

/* The player is hurt by a shot of the winged pig. */
void wingedForkPigShotContact(TObj *o, TObj *e)
{
    if (o->active & 2) return;
    if ((unsigned short)(o->d->p.whole - e->d->p.whole + 0x2d) >= 0x5b) return;
    if ((unsigned short)((o->h->p.whole - e->h->p.whole) + (e->box0 + o->box0)) > e->box1 + o->box1) return;
    if ((unsigned short)((o->y.p.whole - e->y.p.whole) + (e->box2 + o->box2)) > o->box3 + e->box3) return;
    if (SPAD.b1a4) return;
    {
        int ah, bh;
        o->active = 2;
        bh = e->h->p.whole;
        ah = o->h->p.whole;
        o->b04 = 2;
        o->step = 0;
        o->state = 0;
        *((unsigned char *)o + 0xd1) = 1;
        o->animFrame = ah < bh;
    }
    decreaseObjectTimer(o, 2);
    SPAD.s19e = 0;
}
#endif
