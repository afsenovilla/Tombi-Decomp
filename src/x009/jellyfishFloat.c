// FUNC 80124e04 872 X009
// MATCHING 80124e04 872
#include "spad.h"
#include "TOBJ.H"

typedef struct { short x, y; } P;

extern short COS_TABLE[], NEG_SIN_TABLE[];
extern void *D_8012EE80[];
extern int angleBetweenPoints(P, P);
extern int AnimAdvance(TObj *);
extern void AnimLoadDuration(TObj *);
extern short probeWallAt(TObj *, short, short, short);
extern short TileCollideAt(TObj *, short, short);

/* Checks if there is a wall in front of the object. */
static __inline__ int blocked(TObj *o)
{
    int d;
    unsigned short f = o->animFrame;
    if ((o->b9d & 2) && f == (o->b9d & 1)) {
        return 1;
    }
    {
        short g = f;
        d = g ? -16 : 16;
        return probeWallAt(o, o->h->p.whole + d, o->y.p.whole + 0x30, g);
    }
}

/* The jellyfish floats towards the player's side. */
void jellyfishFloat(TObj *o)
{
    P a, b;
    short r;
    short c;
    unsigned char st;
    short t;

    st = o->state;
    switch (st) {
    case 0:
        if (!o->visible) {
        o->state++;
        a.x = o->h->p.whole;
        a.y = o->y.p.whole;
        if (o->h->p.whole < (*(short*)((char*)&SPAD.i174 + 2)) + 0xa0) {
            b.x = (*(short*)((char*)&SPAD.i174 + 2)) + 0x20;
            o->animFrame = 0;
        } else {
            b.x = (*(short*)((char*)&SPAD.i174 + 2)) + 0x120;
            o->animFrame = 1;
        }
        b.y = (*(short*)&SPAD.s186) - 0xc8;
        o->d88 = angleBetweenPoints(a, b);
        o->w74 = b.x;
        o->wac = 0;
        o->anim = D_8012EE80[0];
        AnimLoadDuration(o);
        } else {
            o->state = 2;
            AnimAdvance(o);
        }
        break;
    case 1:
        if (o->visible) {
            if (!(o->animFrame & 1)) c = o->h->p.whole < o->w74;
            else c = o->h->p.whole > o->w74;
            if (!c) o->state = st + 1;
            o->velH = 1;
            o->wac = 0;
            o->anim = D_8012EE80[0];
            AnimLoadDuration(o);
        } else {
            if (!(o->animFrame & 1)) c = o->h->p.whole < o->w74;
            else c = o->h->p.whole > o->w74;
            if (c) o->state = 0;
            o->velH = 0xc;
        }
        o->h->raw += (COS_TABLE[(unsigned char)o->d88] * o->velH) << 4;
        o->y.raw += (NEG_SIN_TABLE[(unsigned char)o->d88] * o->velH) << 4;
        r = blocked(o);
        t = TileCollideAt(o, o->h->p.whole, o->y.p.whole + 0x30);
        if (r && t) o->y.p.whole -= 2;
        break;
    case 2:
        if (o->subtype) o->step = 5;
        else o->step = 1;
        o->state = 0;
        break;
    }
}
