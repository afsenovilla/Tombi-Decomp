// VERSION SLPM_80165 slpm80165 8005DF08 16
#if defined(VERSION_SLPM_80165)
// Demo version: JP C of src/CheckCallback_slps01144.c (CheckCallback_slps01144) (1.000 masked) [-O2 -G0] (tools/demo_sweep.py)
extern unsigned short D_8009C00A_slpm80165;

/* Psy-Q libetc: tells whether the program is inside an interrupt callback. */
unsigned short func_8005DF08_slpm80165(void)
{
    return D_8009C00A_slpm80165;
}
#endif
