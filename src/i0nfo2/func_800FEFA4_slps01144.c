// VERSION SLPS_01144 info2 800FEFA4 12
// JP version of PAL i0nfo2 800fde60 (stubFreeObj800FDE60.c)
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"

/* Marks the object for removal. */
void func_800FEFA4(TObj *o)
{
    o->b04 = 3;
}
#endif
