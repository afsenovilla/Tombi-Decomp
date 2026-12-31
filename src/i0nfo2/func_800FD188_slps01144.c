// VERSION SLPS_01144 info2 800FD188 12
// JP version of PAL i0nfo2 800fc044 (stubFreeObj800FC044.c)
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"

/* Marks the object for removal. */
void func_800FD188(TObj *o)
{
    o->b04 = 3;
}
#endif
