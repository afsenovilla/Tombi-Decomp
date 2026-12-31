// VERSION BETA_980203 x00 8010DD5C 788
#if defined(VERSION_BETA_980203)
// Beta version: JP C of src/playerStepRiseToCeiling.c (func_80109948) (1.000 masked) [-O2 -G0] (tools/demo_sweep.py)
#include "TOBJ.H"
#define B(o, k) (*(unsigned char *)((char *)(o) + (k)))
#define S16(o, k) (*(short *)((char *)(o) + (k)))
extern void FUN_800eeb5c(TObj *, int);
extern void FUN_8001e5f4(int, int);
extern void FUN_8001fec0(TObj *);
extern int FUN_8003facc(TObj *);
extern void FUN_8001e560(int, int);
extern int probeFlaggedSegmentA(short, short, short);
extern TObj *PLAYER_EXT;
extern unsigned short TICK_COUNT;

/* Step 0x15 of the player: rises until it finds a ceiling that can be crossed. When it is used is not
 * certain. */
void func_8010DD5C_beta980203(TObj *o)
{
    short v;
    short a;
    unsigned short hx;

    switch (o->state) {
    case 0:
        FUN_800eeb5c(o, 0x1b);
        o->wb6 = 0;
        S16(PLAYER_EXT, 2) = 0;
        B(o, 0xa2) = 3;
        B(o, 0xaa) = 1;
        o->wb0 = 0;
        o->wb2 = 0;
        o->velH = 0;
        o->velV = 0;
        o->d8c = 0;
        o->timer = 0xf;
        FUN_8001e5f4(4, 0x7f);
        o->state++;
    case 1:
        FUN_8001fec0(o);
        if (--o->timer == 0) {
            o->timer = 8;
            FUN_800eeb5c(o, 0x17);
            o->state++;
        }
        break;
    case 2:
        if (FUN_8003facc(o) == 0) o->y.raw -= 0x18000;
        FUN_8001fec0(o);
        if ((TICK_COUNT & 0xf) == 0) FUN_8001e560(0x1d, 0);
        v = o->y.p.whole - 8;
        hx = o->h->p.whole + 8;
        a = (short)(o->d->p.whole / 90) * 90;
        if ((probeFlaggedSegmentA(o->h->p.whole - 8, v, a) & 2) || (probeFlaggedSegmentA(hx, v, a) & 2)) {
            o->d->p.whole = (short)(o->d->p.whole / 90) * 90;
            o->b04 = 1;
            o->step = 0x16;
            o->state = 0;
        }
        break;
    case 3:
        FUN_8001fec0(o);
        o->y.raw += o->velY << 8;
        o->velY += 0x10;
        v = o->y.p.whole - 8;
        hx = o->h->p.whole + 8;
        a = (short)(o->d->p.whole / 90) * 90;
        if ((probeFlaggedSegmentA(o->h->p.whole - 8, v, a) & 2) || (probeFlaggedSegmentA(hx, v, a) & 2)) {
            o->d->p.whole = (short)(o->d->p.whole / 90) * 90;
            o->b04 = 1;
            o->step = 0x16;
            o->state = 0;
        }
        break;
    }
}
#endif
