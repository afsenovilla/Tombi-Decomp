// FUNC 80139a80 172 X001
// MATCHING 80139a80 172
#include "gcd.h"
#include "TOBJ.H"
#include "gamestate.h"

extern TObj *allocObjectLayer2(void);

/* Creates the child who looks for flower seeds, while the event is not over. */
void spawnLostSeedKidDwarf(TObj *o)
{
    TObj *n;

    if (GCD.bcdb2 < 2) {
        if (GAME.area00_eventControl & 0x100) {
            o->b04 = 3;
        } else {
            n = allocObjectLayer2();
            if (n) {
                n->active = 1;
                n->type = 0x16;
                n->b0a = 2;
                n->a.p.whole = 0x105b;
                n->y.p.whole = -0x506;
                n->animFrame = 0;
                n->subtype = 0;
                n->b0c = 0;
                n->b.p.whole = 0x47a;
                *(TObj **)&o->category = n;
            }
            o->b04 = 1;
        }
    } else {
        o->b04 = 3;
    }
}
