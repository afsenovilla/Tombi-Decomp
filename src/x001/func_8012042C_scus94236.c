// VERSION SCUS_94236 x01 8012042C 428
// FLAGS.SCUS_94236 -O2 -G0 -fno-strength-reduce
#if defined(VERSION_SCUS_94236)
// USA version: JP C of src/x001/func_8011FFFC_slps01144.c (func_8011FFFC_slps01144) (1.000 masked) [-O2 -G0 -fno-strength-reduce] (tools/demo_sweep.py)
#include "spad.h"
#include "TOBJ.H"


extern void *D_8013DA28[];
void ObjListPush_1F80022C(TObj *o);
void freeObjectLayer7(TObj *o);

/* Handler of a background sprite that moves slower than the camera, by its depth. */
void func_8012042C_scus94236(TObj *o)
{
    switch (o->b04) {
    case 0: {
        int x, d;
        o->w1e = 11;
        o->b0d = 0;
        o->anim = D_8013DA28[o->b0c];
        x = o->a.p.whole;
        d = ((int*)&SPAD.i2d4)[0];
        o->b0f = 0;
        o->d30 = x;
        o->b.p.whole = 0;
        o->d34 = o->y.p.whole;
        o->d38 = 2112;
        o->b04++;
        o->d3c = d;
    }
        break;
    case 1:
        switch (o->subtype) {
        case 0:
            o->visible = 1;
            ObjListPush_1F80022C(o);
            break;
        case 1: {
            short t; unsigned int u;
            u = o->d30; u -= (*(unsigned short*)((char*)&SPAD.i174 + 2)); t = u;
            if (t < -0x100) {
                t = (u & 0xfff) >> 3;
            } else {
                t = t >> 3;
            }
            if ((short)t < 0x160) {
                o->a.p.whole = t;
                t = o->d34 - ((unsigned short*)&SPAD.s186)[0];
                if ((short)t < o->d38) t = o->d38;
                t = (t & 0xfff) >> 4; o->y.p.whole = t;
                o->visible = 1;
                ObjListPush_1F80022C(o);
            }
            break;
        }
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
