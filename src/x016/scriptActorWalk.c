// FUNC 80113888 300 X016
// MATCHING 80113888 300
#include "TOBJ.H"
extern void AnimAdvance(TObj *o);
extern void TileCollideAt(TObj *o, int x, int y);
extern unsigned short GAME;

/* Actor of a scene script: walks for a time. */
void scriptActorWalk(TObj *o)
{
    switch (o->state) {
    case 0:
        o->state++;
    case 1:
        AnimAdvance(o);
        o->h->raw += o->velX * 0x100;
        *(volatile int *)&o->y.raw += 0x40000;
        if (GAME == 2) {
            if (o->h->p.whole < 0x2b)
                o->h->p.whole = 0x2b;
            if (o->h->p.whole > 0x130)
                o->h->p.whole = 0x130;
        }
        TileCollideAt(o, o->h->p.whole, (short)(o->y.p.whole + o->box3 - o->box2));
        if (--o->timer == 0) {
            o->b6a = 0;
            o->step = 0;
            o->state = 0;
        }
    }
}
