// VERSION SLPS_01144 info2 800FFC60 12
// JP version of PAL i0nfo2 800feb1c (stubFreeObj800FEB1C.c)
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"

/* Marks the object for removal. */
void func_800FFC60(TObj *o)
{
    o->b04 = 3;
}
#endif
