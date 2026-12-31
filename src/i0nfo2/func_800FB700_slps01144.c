// VERSION SLPS_01144 info2 800FB700 12
// JP version of PAL i0nfo2 800fa5bc (stubFreeObj800FA5BC.c)
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"

/* Marks the object for removal. */
void func_800FB700(TObj *o)
{
    o->b04 = 3;
}
#endif
