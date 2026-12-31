// FUNC 8011e3b4 352 X006
// MATCHING 8011e3b4 352
#include "spad.h"
#include "gvars.h"
#include "TOBJ.H"
typedef struct { TObj t; char pc0[0xd0 - 0xc0]; short wd0; } TD;
extern void spawnImpactEffect(int, int, int, int);

/* Checks if the two collision boxes overlap. */
static __inline__ int ovl(TObj *a, TObj *b)
{
    if ((unsigned short)(a->d->p.whole - b->d->p.whole + 0x14) >= 0x29) {
        return 0;
    }
    if ((unsigned short)(a->h->p.whole - b->h->p.whole + (a->box0 + b->box0)) > a->box1 + b->box1) {
        return 0;
    }
    return (unsigned short)(a->y.p.whole - b->y.p.whole + (a->box2 + b->box2)) <= a->box3 + b->box3;
}

/* The bike hits a pig with a pitchfork, which faints, and the bike falls. */
void pitchforkPigContact(TObj *o, TObj *e)
{
    TD *p;

    if (GVARS.playerLanded && ovl(o, e) && SPAD.b1a4 == 0) {
        int eh, oh;
        e->active = 2;
        eh = e->h->p.whole;
        oh = o->h->p.whole;
        e->b04 = 2;
        e->step = 0;
        e->state = 0;
        e->animFrame = eh < oh;
        spawnImpactEffect(0, e->a.p.whole, e->y.p.whole, e->b.p.whole);
        p = (*(TD **)&GVARS.p4c);
        p->t.step = 4;
        p->t.state = 0;
        p->wd0 -= 0x10;
        if (p->wd0 < 0) {
            p->wd0 = 0;
        }
        SPAD.s19e = 0;
    }
}
