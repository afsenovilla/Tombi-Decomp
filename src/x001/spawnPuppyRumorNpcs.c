// FUNC 8013a0d8 284 X001
// MATCHING 8013a0d8 284
#include "gcd.h"
#include "TOBJ.H"

extern TObj *allocObjectLayer2(void);

/* Creates the characters who tell about the puppies, while their event is open. */
void spawnPuppyRumorNpcs(TObj *o)
{
    TObj *n, *m;
    unsigned char k;

    if (GCD.bcffa == 0 && GCD.bd0b2 == 0 && (k = GCD.bceab) != 0 && k != 0xff) {
        if (k < 3) {
            n = allocObjectLayer2();
            if (n) {
                n->active = 1;
                n->type = 0x16;
                n->b0a = 2;
                n->a.p.whole = 0xacd;
                n->animFrame = 0;
                n->subtype = 0;
                n->b0c = 0;
                n->y.p.whole = -0x10a;
                n->b.p.whole = 0;
                *(TObj **)&o->category = n;
            }
            m = allocObjectLayer2();
            if (m) {
                m->active = 1;
                m->type = 0x17;
                m->b0a = 2;
                m->a.p.whole = 0x9a8;
                m->animFrame = 0;
                m->subtype = 0;
                m->b0c = 0;
                m->y.p.whole = -0x200;
                m->b.p.whole = 0;
                *(TObj **)&o->timer = m;
                m->d90 = (int)n;
            }
            o->b04 = 1;
        } else {
            o->b04 = 3;
        }
    } else {
        o->b04 = 3;
    }
}
