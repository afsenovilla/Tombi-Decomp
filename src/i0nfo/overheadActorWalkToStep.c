// FUNC 800ed100 464 I0NFO
// MATCHING 800ed100 464
#include "TOBJ.H"
extern int MulNegSin(int a, int r);
extern int MulCosDup(int a, int r);
extern void AnimAdvance(TObj *o);
extern void overheadCollideMapTile(TObj *o, int x, int y, int z);
extern unsigned char D_8009C942;

/* The character walks to a given point. */
void overheadActorWalkToStep(TObj *o)
{
    short a;
    switch (o->state) {
    case 0:
        o->velX = 0x100;
        o->state++;
    case 1:
        if (D_8009C942 == 0) {
            AnimAdvance(o);
            if (o->b69 != o->animFrame + 1) {
                a = o->animFrame << 6;
                o->h->raw += (short)MulCosDup(a, o->velX) << 8;
                o->y.raw += (short)MulNegSin(a, o->velX) << 8;
                overheadCollideMapTile(o, o->h->p.whole, o->y.p.whole, o->animFrame * 2);
            } else {
                o->b69 = 0;
            }
            switch (o->animFrame & 3) {
            case 0:
                if (o->d84 < o->h->p.whole) {
                    o->h->p.whole = o->d84;
                    o->b6a = 0; o->step = 0; o->state = 0;
                }
                break;
            case 1:
                if (o->y.p.whole < o->d88) {
                    o->y.p.whole = o->d88;
                    o->b6a = 0; o->step = 0; o->state = 0;
                }
                break;
            case 2:
                if (o->h->p.whole < o->d84) {
                    o->h->p.whole = o->d84;
                    o->b6a = 0; o->step = 0; o->state = 0;
                }
                break;
            case 3:
                if (o->d88 < o->y.p.whole) {
                    o->y.p.whole = o->d88;
                done:
                    o->b6a = 0;
                    o->step = 0;
                    o->state = 0;
                }
                break;
            }
        }
        break;
    }
}
