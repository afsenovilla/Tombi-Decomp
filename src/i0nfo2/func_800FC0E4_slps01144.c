// VERSION SLPS_01144 info2 800FC0E4 12
// JP version of PAL i0nfo2 800fafa0 (stubFreeObj800FAFA0.c)
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"

/* Marks the object for removal. */
void func_800FC0E4(TObj *o)
{
    o->b04 = 3;
}
#endif
