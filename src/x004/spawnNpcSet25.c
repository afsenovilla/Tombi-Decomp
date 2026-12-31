// FUNC 8012d788 556 X004
// MATCHING 8012d788 556
#include "gcd.h"
#include "TOBJ.H"
typedef struct {
    short f0, f2, f4, f6, f8, fa, fc, fe, f10, f12, f14, f16, f18, f1a;
} E28;
extern E28 *D_801313C0;
extern TObj *allocObjectLayer2(void);
extern TObj *allocObjectLayer4(void);

/* Creates another group of characters of the mansion. */
void spawnNpcSet25(TObj *o)
{
    E28 *base;
    E28 *p;
    short i;
    TObj *n;

    base = D_801313C0;
    i = 0;
    p = base;

    for (; p->f0 != 0xff; p = &base[++i]) {
        if (*(volatile unsigned short *)&p->f0 & 0x80) {
            n = allocObjectLayer4();
            if (n == 0) continue;
            n->active = 1;
            n->type = 0x1a;
            n->b0a = 0x10;
            n->animFrame = p->f2;
            n->subtype = p->f18;
            n->b0c = p->f1a;
            n->a.p.whole = p->f12;
            n->y.p.whole = p->f14;
            n->b.p.whole = p->f16;
        } else {
            n = allocObjectLayer2();
            if (n) {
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
            }
            if ((n->wba & 0xffff) == 1) {
                if (((unsigned char*)&GCD.bce41)[0] != 1) n->b04 = 2;
                if (((unsigned char*)&GCD.bce41)[0x19c]) n->b04 = 2;
            }
        }
    }
}
