// FUNC 8011724c 972 X005
// MATCHING 8011724c 972
#include "gcd.h"
#include "gv2.h"
#include "TOBJ.H"
typedef struct {
    short f0, f2, f4, f6, f8, fa, fc, fe, f10, f12, f14, f16, f18, f1a;
} E28;
extern E28 *D_80117AC8[];
extern TObj *allocObjectLayer2(void);
extern TObj *allocObjectLayer4(void);

/* Creates the characters of Baccus Village by the state of the story. */
void spawnNpcSet09(TObj *o)
{
    E28 *base;
    E28 *p;
    short i;
    TObj *n;

    base = D_80117AC8[GCD.bceed];
    i = 0;
    p = base;

    for (; p->f0 != 0xff; p = &base[++i]) {
        if (p->fe == 3 && GCD.bd0da == 0) continue;
        if (p->f0 & 0x80) {
            TObj *m = allocObjectLayer4();
            if (m == 0) continue;
            m->active = 1;
            m->type = 0x1a;
            m->b0a = 0x10;
            m->animFrame = p->f2;
            m->subtype = p->f18;
            m->b0c = p->f1a;
            m->a.p.whole = p->f12;
            m->y.p.whole = p->f14;
            m->b.p.whole = p->f16;
        } else {
            n = allocObjectLayer2();
            if (n == 0) continue;
            n->active = 3;
            n->type = 0x32;
            n->b0a = 0;
            n->animFrame = p->f2;
            n->subtype = p->f18;
            n->b0c = p->f1a;
            n->a.p.whole = p->f12;
            n->y.p.whole = p->f14;
            n->b.p.whole = p->f16;
            n->wb4 = p->f4;
            n->wb8 = p->f10;
            n->wba = p->fe;
            n->w74 = p->f6;
            n->w76 = p->f8;
            n->w78 = p->fa;
            n->w7a = p->fc;
            n->d90 = (int)o;
            if (((unsigned char*)&GV2.bc3)[0] & 0x10) {
                n->subtype += 2;
                n->y.p.whole -= 0xc;
            }
        }
    }
    n = allocObjectLayer2();
    if (n != 0) {
        n->active = 3;
        n->type = 0x32;
        n->animFrame = 1;
        n->a.p.whole = 0x100;
        n->y.p.whole = -0x30;
        n->b0a = 0;
        n->subtype = 0;
        n->b0c = 0;
        n->b.p.whole = 0;
        n->wb4 = 0;
        n->wb8 = 0;
        n->wba = 5;
        n->w74 = 0;
        n->w76 = 0;
        n->w78 = 0;
        n->w7a = 0;
        n->d90 = (int)o;
        if (((unsigned char*)&GV2.bc3)[0] & 0x10) {
            n->subtype += 2;
            n->y.p.whole -= 0xc;
        }
        if (GCD.bcdde == 0) n->b04 = 2;
    }
    n = allocObjectLayer2();
    if (n != 0) {
        n->active = 3;
        n->type = 0x32;
        n->animFrame = 1;
        n->a.p.whole = 0xf2;
        n->y.p.whole = -0x90;
        n->b.p.whole = 0x5a;
        n->b0a = 0;
        n->subtype = 0;
        n->b0c = 0;
        n->wb4 = 0;
        n->wb8 = 0;
        n->wba = 6;
        n->w74 = 0;
        n->w76 = 0;
        n->w78 = 0;
        n->w7a = 0;
        n->b68 = 0;
        n->d90 = (int)o;
        if (((unsigned char*)&GV2.bc3)[0] & 0x10) {
            n->subtype += 2;
            n->y.p.whole -= 0xc;
        }
        if (GCD.bce0c == 0) n->b04 = 2;
        if (GCD.bd008 != 0) n->b04 = 2;
    }
}
