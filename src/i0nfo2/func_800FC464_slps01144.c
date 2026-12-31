// VERSION SLPS_01144 info2 800FC464 12
// JP version of PAL i0nfo2 800fb320 (stubFreeObj800FB320.c)
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"

/* Marks the object for removal. */
void func_800FC464(TObj *o)
{
    o->b04 = 3;
}
#endif
