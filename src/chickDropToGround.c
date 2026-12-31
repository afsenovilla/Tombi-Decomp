// FUNC 8012dcfc 400 X000
// MATCHING 8012dcfc 400
#include "TOBJ.H"
extern void AnimAdvance(TObj *o);
extern void AnimLoadDuration(TObj *o);
extern unsigned Rand(void);
extern short TileCollideAt(TObj *o, int x, int y);
extern void *CHICK_ANIM;
extern char MOVE_TABLE_0[];

/* Step of a chick: falls to the ground. */
void chickDropToGround(TObj *o)
{
    short v;
    unsigned short u;
    switch (o->state) {
    case 0:
        o->active = 2;
        o->movetab = MOVE_TABLE_0;
        o->animFrame = Rand() & 1;
        o->wac = 0;
        o->anim = CHICK_ANIM;
        if (o->b0c == 0) o->velY = -0x400;
        else o->velY = 0x80;
        v = o->h->p.whole;
        o->velV = o->y.p.whole;
        o->velH = v;
        AnimLoadDuration(o);
        o->state = 1;
        break;
    case 1:
        AnimAdvance(o);
        o->y.raw += o->velY * 0x100;
        o->velY += 0x20;
        if (o->velY > 0) o->state = 2;
        break;
    case 2:
        AnimAdvance(o);
        o->y.raw += o->velY * 0x100;
        v = o->y.p.whole + 0x10;
        o->velY += 0x20;
        if (TileCollideAt(o, o->h->p.whole, (short)(v - o->b0c * 16)) != 0) {
            if (o->w7a == 0) o->active = 1;
            o->step = 1;
            o->state = 0;
            o->b69 = 0;
        }
        break;
    }
}
