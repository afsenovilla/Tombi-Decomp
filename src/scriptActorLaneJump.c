// FUNC 80113cc8 624 X000
// MATCHING 80113cc8 624
#include "TOBJ.H"
extern void AnimAdvance(TObj *);
extern short TileCollideAt(TObj *, int, int);

/* Actor of a scene script: jumps to another path. */
void scriptActorLaneJump(TObj *o)
{
    switch (o->state) {
    case 0:
        if (o->w78 > 0)
            o->w7a = (o->d->p.whole + 90) / 90 * 90;
        else
            o->w7a = (o->d->p.whole - 90) / 90 * 90;
        o->b69 = 0;
        o->state++;
    case 1:
        AnimAdvance(o);
        o->h->raw += o->velX << 8;
        o->d->raw += o->w78 << 8;
        if (o->w78 > 0) {
            if (o->d->p.whole > o->w7a)
                o->d->p.whole = o->w7a;
        } else {
            if (o->d->p.whole < o->w7a)
                o->d->p.whole = o->w7a;
        }
        o->y.raw += o->velY << 8;
        o->velY += 0x20;
        if (o->velY > 0)
            o->state = 2;
        break;
    case 2:
        AnimAdvance(o);
        o->h->raw += o->velX << 8;
        o->d->raw += o->w78 << 8;
        if (o->w78 > 0) {
            if (o->d->p.whole > o->w7a)
                o->d->p.whole = o->w7a;
        } else {
            if (o->d->p.whole < o->w7a)
                o->d->p.whole = o->w7a;
        }
        o->y.raw += o->velY << 8;
        o->velY += 0x20;
        if (TileCollideAt(o, o->h->p.whole, (short)(o->y.p.whole + (o->box3 - o->box2)))) {
            o->b6a = 0;
            o->step = 0;
            o->state = 0;
            o->b69 = 0;
        }
        break;
    }
}
