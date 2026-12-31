// FUNC 801230d0 608 X010
// MATCHING 801230d0 608
#include "spad.h"
#include "gvars.h"
#include "TOBJ.H"
extern short NEG_SIN_TABLE[];
extern int AnimAdvance(TObj *);
extern short probeWallAt(TObj *, short, short, short);
extern short FUN_80040278(TObj *, short, short); /* TileCollideAt */

/* Checks if the object is on the screen. */
static __inline__ int OnScreen(TObj *o)
{
    if ((unsigned short)(o->y.p.whole - (*(unsigned short*)((char*)&SPAD.i16c + 2)) + 0xb0) > 0x160)
        return 0;
    return (unsigned short)(o->h->p.whole - (*(unsigned short*)((char*)&SPAD.i168 + 2)) + 0x12c) < 0x259;
}

/* The leaf butterfly flies away. */
void leafButterflyFlutter(TObj *o)
{
    unsigned char *c;

    switch (o->state) {
    case 0:
        o->timer = 4;
        if (o->animFrame)
            o->velH = -0x100;
        else
            o->velH = 0x100;
        o->velY = 0;
        o->velX = 0;
        o->state++;
    case 1:
        AnimAdvance(o);
        o->h->raw += o->velH << 8;
        o->y.raw = o->y.raw + ((NEG_SIN_TABLE[o->d84] * o->velH) >> 4) - 0x8000;
        o->d84 = (o->d84 + 2) & 0xff;
        probeWallAt(o, o->h->p.whole, o->y.p.whole + 0x10, o->animFrame);
        FUN_80040278(o, o->h->p.whole, o->y.p.whole + 8);
        if (o->d84 == 0 && --o->timer == -1) {
            o->timer = 8;
            o->state++;
        }
        break;
    case 2:
        AnimAdvance(o);
        if (--o->timer == -1) {
            o->state = 0;
            o->velH = -o->velH;
            o->animFrame = 1 - o->animFrame;
        }
        break;
    }
    if (o->visible == 0 && !OnScreen(o)) {
        o->active = 2;
        o->b04 = 3;
        c = &GVARS.b59;
        (*c)--;
    }
}
