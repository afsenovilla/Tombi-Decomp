// FUNC 80113b6c 340 X002
// MATCHING 80113b6c 340
#include "TOBJ.H"
extern void AnimAdvance(TObj *);
extern short TileCollideAt(TObj *, int, int);

/* Actor of a scene script: jumps and lands. */
void scriptActorJump(TObj *o)
{
    switch (o->state) {
    case 0:
        o->b69 = 0;
        o->state++;
    case 1:
        AnimAdvance(o);
        o->h->raw = o->h->raw + o->velX * 0x100;
        o->y.raw = o->y.raw + o->velY * 0x100;
        o->velY = o->velY + 0x20;
        if (o->velY > 0) o->state = 2;
        break;
    case 2:
        AnimAdvance(o);
        o->h->raw = o->h->raw + o->velX * 0x100;
        o->y.raw = o->y.raw + o->velY * 0x100;
        o->velY = o->velY + 0x20;
        if (o->b69 == 0 &&
            TileCollideAt(o, o->h->p.whole, (short)(o->y.p.whole + (unsigned short)(o->box3 - o->box2))) == 0)
            return;
        o->b6a = 0;
        o->step = 0;
        o->state = 0;
        o->b69 = 0;
        break;
    }
}
