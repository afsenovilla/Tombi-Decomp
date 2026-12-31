// VERSION SCUS_94236 x00 80121A74 396
#if defined(VERSION_SCUS_94236)
// USA version: JP C of src/updateA00FarBackdropEast.c (func_80121700_slps01144) (1.000 masked) [-O2 -G0] (tools/demo_sweep.py)
#include "TOBJ.H"
extern void *A00_FAR_BACKDROP_EAST_ANIMS[];
extern int DAT_1f8002d4[];
extern short SCREEN_ORIGIN_X;
extern unsigned short SCREEN_ORIGIN_Y;
extern void ObjListPush_1F80022C(TObj *, int);
extern void freeObjectLayer7(TObj *);

/* Handler of the far backdrop of the east part of area 0, which scrolls slower than the camera. */
void func_80121A74_scus94236(TObj *o)
{
    unsigned short v, t;
    short r;

    switch (o->b04) {
    case 0:
        o->w1e = 0xc;
        o->b0d = 0;
        o->anim = A00_FAR_BACKDROP_EAST_ANIMS[o->b0c];
        o->d3c = DAT_1f8002d4[0];
        o->b0f = 0;
        o->d30 = o->h->p.whole;
        o->d34 = o->y.p.whole;
        o->b04++;
        break;
    case 1:
        r = SCREEN_ORIGIN_X;
        v = r;
        if (r >= 0x719) {
            if (o->b0c) {
                v = (short)(o->d30 - v) >> 3;
            } else {
                t = o->d30 - v;
                if ((short)t < -0x200)
                    v = ((unsigned)t & 0xfff) >> 3;
                else
                    v = (short)t >> 3;
                if ((short)v >= 0x180)
                    break;
            }
            o->a.p.whole = v;
            o->y.p.whole = ((unsigned)(o->d34 - SCREEN_ORIGIN_Y) & 0xfff) >> 4;
            *(volatile short *)&o->b.p.whole = 0;
            { int one = 1; *(volatile unsigned char *)&o->visible = one; ObjListPush_1F80022C(o, one); }
        }
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        freeObjectLayer7(o);
        break;
    }
}
#endif
