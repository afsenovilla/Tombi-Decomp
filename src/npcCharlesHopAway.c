// FUNC 801346c0 704 X000
// MATCHING 801346c0 704
#include "TOBJ.H"
extern void *DAT_8013ac2c;
extern void *DAT_8013ac30;
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern int TileCollideAt(TObj *, short, short);

/* Step of Charles: hops away to the left. */
void npcCharlesHopAway(TObj *o)
{
    short r;
    short v;

    switch (o->state) {
    case 0:
        o->anim = DAT_8013ac2c;
        AnimLoadDuration(o);
        o->animFrame = 1;
        o->velX = -0xc0;
        o->velY = -0x100;
        o->state++;
    case 1:
        AnimAdvance(o);
        o->h->raw += o->velX << 8;
        o->y.raw += o->velY << 8;
        o->velY += 0x20;
        if (o->velY > 0)
            o->state++;
        break;
    case 2:
        AnimAdvance(o);
        o->h->raw += o->velX << 8;
        o->y.raw += o->velY << 8;
        o->velY += 0x20;
        r = TileCollideAt(o, o->h->p.whole, o->y.p.whole + (o->box3 - o->box2));
        if (o->b69 | r) {
            o->active = 4;
            o->anim = DAT_8013ac30;
            AnimLoadDuration(o);
            o->state++;
        }
        break;
    case 3:
        if (AnimAdvance(o)) {
            o->anim = DAT_8013ac2c;
            AnimLoadDuration(o);
            v = 0x300;
            if (o->animFrame & 1)
                v = -0x300;
            o->velX = v;
            o->velY = -0x300;
            o->state++;
        }
        break;
    case 4:
        AnimAdvance(o);
        o->h->raw += o->velX << 8;
        o->y.raw += o->velY << 8;
        o->velY += 0x20;
        if (o->velY > 0)
            o->state++;
        break;
    case 5:
        AnimAdvance(o);
        o->h->raw += o->velX << 8;
        o->y.raw += o->velY << 8;
        o->velY += 0x20;
        r = TileCollideAt(o, o->h->p.whole, o->y.p.whole + (o->box3 - o->box2));
        if (r)
            o->state = 3;
        break;
    }
    if (o->visible == 0) {
        o->b04 = 3;
        o->step = 0;
        o->state = 0;
    }
}
