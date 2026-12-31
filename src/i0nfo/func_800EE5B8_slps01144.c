// VERSION SLPS_01144 info 800EE5B8 8
// JP version of PAL i0nfo 800ed0f8 (overheadActorHide.c)
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"

/* Hides the character. */
void func_800EE5B8(TObj *o)
{
    o->visible = 0;
}
#endif
