// FUNC 80126890 1104 X009
// MATCHING 80126890 1104
#include "TOBJ.H"

extern void *D_8012EE94[], *D_8012EE80[];
extern char D_8012EEF0[];
extern char D_8012EF10[];
extern char D_8012EF30[];
extern char D_8012EF54[];
static void *D_8012EE84[4] = {
    D_8012EEF0, D_8012EF10, D_8012EF30, D_8012EF54,
};
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern void playSFX(int);
extern short probeWallAt(TObj *, short, short, short);
extern short TileCollideAt(TObj *, short, short);

#define WALLCHK(o, r)                                                       \
    {                                                                       \
        t = (o)->b9d;                                                       \
        af = (o)->animFrame;                                                \
        if ((t & 2) && af == (t & 1))                                       \
            r = 1;                                                          \
        else {                                                              \
            f = af;                                                         \
            if (f)                                                          \
                d = -0x10;                                                  \
            else                                                            \
                d = 0x10;                                                   \
            r = probeWallAt(o, (o)->h->p.whole + d, (o)->y.p.whole + 0x30, f); \
        }                                                                   \
    }

/* The jellyfish is thrown back after a hit. */
void jellyfishHit(TObj *o)
{
    unsigned char t;
    unsigned short af;
    int r;
    short f, d;

    switch (o->state) {
    case 0:
        o->active = 3;
        o->state++;
        if (o->animFrame) {
            o->velH = -0x280;
            o->velX = 0x200;
        } else {
            o->velH = 0x280;
            o->velX = -0x200;
        }
        o->timer = 0x20;
        o->wac = 0;
        o->anim = D_8012EE84[0];
        AnimLoadDuration(o);
        o->b0a = 0;
        o->d8c = 0;
        o->w9a = 0;
        playSFX(0x9c);
        break;
    case 1:
        AnimAdvance(o);
        o->h->raw += o->velH << 8;
        WALLCHK(o, r);
        if (r) {
            o->state = 3;
            o->velV = 0x200;
            o->velY = -0x10;
            o->timer = 0;
            o->wac = 4;
            o->velH += o->velX;
            o->anim = D_8012EE94[0];
            AnimLoadDuration(o);
            break;
        }
        TileCollideAt(o, o->h->p.whole, o->y.p.whole + 0x30);
        if (--o->timer == -1) {
            o->wac = 4;
            o->state++;
            o->anim = D_8012EE94[0];
            AnimLoadDuration(o);
            o->velH += o->velX;
        }
        break;
    case 2:
        o->h->raw += o->velH << 8;
        WALLCHK(o, r);
        if (!r)
            TileCollideAt(o, o->h->p.whole, o->y.p.whole + 0x30);
        if (AnimAdvance(o))
            o->state = 4;
        break;
    case 3:
        if (AnimAdvance(o)) {
            o->wac = 0;
            o->anim = D_8012EE80[0];
            AnimLoadDuration(o);
        }
        o->h->raw -= o->velH << 8;
        WALLCHK(o, r);
        o->y.raw -= o->velV << 8;
        o->velV += o->velY;
        if (o->velV < -0x1ff)
            o->state = 4;
        TileCollideAt(o, o->h->p.whole, o->y.p.whole + 0x30);
        break;
    case 4:
        o->timer = 0x20;
        o->wac = 0;
        o->state++;
        o->anim = D_8012EE80[0];
        AnimLoadDuration(o);
        break;
    case 5:
        AnimAdvance(o);
        if (--o->timer == -1) {
            o->active = 1;
            o->b04 = 1;
            o->step = 0;
            o->state = 0;
            o->animFrame = 1 - o->animFrame;
        }
        break;
    }
}
