// VERSION PCPX_96084 tomba 80093E84 40
// FLAGS -O2 -G0
#if defined(VERSION_PCPX_96084)
extern int D_800CCB94;
extern void func_80093ECC_pcpx96084(void);

/* Reads the controllers through the BIOS and returns the pressed buttons as set bits. */
int func_80093E84_pcpx96084(void)
{
    func_80093ECC_pcpx96084();
    return ~D_800CCB94;
}
#endif
