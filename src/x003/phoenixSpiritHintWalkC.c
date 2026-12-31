// FUNC 80129240 496 X003
// MATCHING 80129240 496
#include "gcd.h"
#include "TOBJ.H"

#if defined(VERSION_SLPS_01144)  /* JP: other contents, the retail table at its JP address */
extern short D_80134F8A[];
#define D_80135D8E D_80134F8A
#elif defined(VERSION_SCUS_94236)  /* USA: the PAL pointers are other addresses; the retail table at its USA address */
extern short D_801350DE[];
#define D_80135D8E D_801350DE
#elif defined(VERSION_SCES_01331_R0)  /* PAL Rev 0: the PAL pointers are other addresses; the retail table at its Rev 0 address */
extern short D_8013584A[];
#define D_80135D8E D_8013584A
#else
static short D_80135D8E[21] = {
    2, -0x5cb0, -0x7fed, 0x180c, 0x2010, 6, 7, -0x65e0,
    -0x7fed, 0x180c, 0x2010, 0xa, 2, -0x5c98, -0x7fed, 0x180c,
    0x2010, 6, 8, -0x7048, -0x7fed,
};
#endif
extern int SPR_DATA[];
void AnimAdvance(TObj *o);
short MulNegSinScaled(int a, int b);

/* A character of the third group flies across the scene in waves. */
void phoenixSpiritHintWalkC(TObj *o)
{
    switch (o->state) {
    case 0:
        o->animFrame = 0;
        o->d30 = o->h->p.whole;
        o->velX = -0x180;
        o->velY = 0x20;
        o->w1e = 1;
        o->d34 = o->y.p.whole;
        o->d84 = 0;
        o->subtype = 1;
        o->d3c = SPR_DATA[D_80135D8E[0]];
        o->state++;
        break;
    case 1:
        AnimAdvance(o);
        o->h->raw += o->velX << 8;
        o->d84 = (o->d84 + 4) & 0xfff;
        o->y.p.whole = MulNegSinScaled(*(short *)&o->d8c, 0x40) + o->d34;
        if (o->h->p.whole < 0x12fc) {
            o->h->p.whole = 0x12fc;
            o->velY = 0x40;
            o->state++;
        }
        break;
    case 2:
        AnimAdvance(o);
        o->y.raw += o->velY << 8;
        o->velY += 8;
        if (o->velY > 0x180) o->velY = 0x180;
        if (o->y.p.whole >= -0x961) {
            o->y.p.whole = -0x962;
            o->velY = 0;
            o->timer = 0x1e;
            o->state++;
        }
        break;
    case 3:
        if (--o->timer <= 0) {
            o->timer = 0x3c;
            o->state++;
        }
        break;
    case 4:
        if (--o->timer <= 0) {
            o->step = 0;
            o->state = 0;
            GCD.bcef0 = 1;
        }
        break;
    }
}
