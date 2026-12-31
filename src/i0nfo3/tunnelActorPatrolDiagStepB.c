// FUNC 800ed2bc 560 I0NFO3
// MATCHING 800ed2bc 560
#include "TOBJ.H"
#include "raw7.h"
extern void func_8001FE94(TObj *o, int n); /* AnimJump */
extern void func_8001FEC0(TObj *o); /* AnimAdvance */
extern void **TUNNEL_ACTOR_ANIMS[][3];

/* Sets an animation of the object. */
static inline void setAnim(TObj *o, int i, short n)
{
    short f = o->animFrame + i;
    o->anim = TUNNEL_ACTOR_ANIMS[o->subtype][0][f];
    func_8001FE94(o, n);
    S16(o, 0xD2) = f;
}

/* The character walks to and fro along the other diagonal, between two sides. */
void tunnelActorPatrolDiagStepB(TObj *o)
{
    switch (o->state) {
    case 0:
        o->animFrame |= 1;
        S16(o, 0x7C) = (o->animFrame & 2) ? -0x80 : 0x80;
        S16(o, 0x7E) = (o->animFrame & 2) ? 0x80 : -0x80;
        setAnim(o, 8, 0);
        o->state++;
    case 1:
        func_8001FEC0(o);
        if (o->b69 - 1 != o->animFrame) {
            o->h->raw += S16(o, 0x7C) << 8;
            o->y.raw += S16(o, 0x7E) << 8;
        }
        o->b69 = 0;
        if ((unsigned short)(o->h->p.whole - S16(o, 0x74)) > S16(o, 0x78) - S16(o, 0x74)) {
            if (o->h->p.whole < S16(o, 0x74)) o->h->p.whole = S16(o, 0x74);
            if (S16(o, 0x78) < o->h->p.whole) o->h->p.whole = S16(o, 0x78);
            if (o->y.p.whole < S16(o, 0x76)) o->y.p.whole = S16(o, 0x76);
            if (S16(o, 0x7A) < o->y.p.whole) o->y.p.whole = S16(o, 0x7A);
            o->animFrame ^= 2;
            S16(o, 0x7C) = -S16(o, 0x7C);
            S16(o, 0x7E) = -S16(o, 0x7E);
            setAnim(o, 8, 0);
        }
        break;
    }
}
