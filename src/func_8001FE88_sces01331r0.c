// VERSION SCES_01331_R0 sces01331r0 8001FE88 12
#if defined(VERSION_SCES_01331_R0)
// SCES_01331_R0 version: JP C of src/func_80020E00_slps01144.c (func_80020E00_slps01144) (1.000 masked) [-O2 -G0] (tools/demo_sweep.py)
/* Puts the object's current timer at its start value. */
void resetAnimTimer(unsigned short *p)
{
    p[22] = p[16];
}
#endif
