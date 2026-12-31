// FUNC 801191c4 524 X003
// MATCHING 801191c4 524
#include "spad.h"
#include "TOBJ.H"

typedef struct {
    char p[0xb4];
    short b4, b6, b8, ba, bc, be, c0, c2, c4, c6, c8, ca, cc, ce, d0;
} E;

extern short TRANSLUCENT_SPRITE_DRIFT_QUAD[];
extern short SCREEN_ORIGIN_X[];
extern int Rand(void);

/* A translucent sprite drifts across the screen and fades. What it shows is not certain. */
void translucentSpriteDrift(TObj *o)
{
    E *e = (E *)o;

    switch (o->step) {
    case 0:
        o->step++;
        o->d->p.whole -= o->subtype * 4;
        break;
    case 1:
        o->step++;
        o->velX = 0x300;
        o->timer = 0x78;
        e->b4 = TRANSLUCENT_SPRITE_DRIFT_QUAD[0];
        e->b6 = TRANSLUCENT_SPRITE_DRIFT_QUAD[1];
        e->b8 = 0;
        e->bc = TRANSLUCENT_SPRITE_DRIFT_QUAD[2];
        e->be = TRANSLUCENT_SPRITE_DRIFT_QUAD[3];
        e->c0 = 0;
        e->c4 = TRANSLUCENT_SPRITE_DRIFT_QUAD[4];
        e->c6 = TRANSLUCENT_SPRITE_DRIFT_QUAD[5];
        e->c8 = 0;
        e->cc = TRANSLUCENT_SPRITE_DRIFT_QUAD[6];
        e->ce = TRANSLUCENT_SPRITE_DRIFT_QUAD[7];
        e->d0 = 0;
        o->a.raw = (SCREEN_ORIGIN_X[0] - 0xa0) << 16;
        { short r = (Rand() & 7) * 24 + 0x10; o->y.raw = ((*(short*)&SPAD.s186) - r) << 16; }
        o->velH = o->subtype << 7;
        break;
    case 2:
        o->h->raw += 0x60000 + (o->velH << 8);
        o->y.raw += -0x8000;
        if (o->timer != 0) {
            e->b4 += o->velX >> 8;
            o->timer--;
            e->bc += o->velX >> 8;
        }
        if (o->h->p.whole + e->c4 > SCREEN_ORIGIN_X[0] + 0x168) o->step = 1;
        break;
    }
}
