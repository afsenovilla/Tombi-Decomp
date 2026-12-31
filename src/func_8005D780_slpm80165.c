// VERSION SLPM_80165 slpm80165 8005D780 40
#if defined(VERSION_SLPM_80165)
// Demo version: PCPX_96084 C of src/func_80093E84_pcpx96084.c (func_80093E84_pcpx96084, twin score 1.000) [-O2 -G0] (tools/demo_sweep.py)
extern int D_800CCB94;
extern void func_80093ECC_pcpx96084(void);

/* Reads the controllers through the BIOS and returns the pressed buttons as set bits. */
int func_80093E84_pcpx96084(void)
{
    func_80093ECC_pcpx96084();
    return ~D_800CCB94;
}
#endif
