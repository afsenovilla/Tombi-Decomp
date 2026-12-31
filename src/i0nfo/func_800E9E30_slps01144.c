// VERSION SLPS_01144 info 800E9E30 116
// JP version of PAL i0nfo 800e8398 (overheadNpcUpdateStep.c)
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"
extern void ObjCullRegister(TObj *o);
extern void AnimAdvance(TObj *o);

/* Animates a simple character while it is on screen. */
void func_800E9E30(TObj *o)
{
    switch (o->step) {
    case 0:
        if (o->step == 0) {
            ObjCullRegister(o);
        } else {
    case 1: case 2: case 3: case 4: case 5:
            ObjCullRegister(o);
        }
        if (o->visible != 0) {
            AnimAdvance(o);
        }
        break;
    case 6:
        break;
    }
}
#endif
