// VERSION PCPX_96084 tomba 8009412C 104
#if defined(VERSION_PCPX_96084)
// PrePre 8 version: JP C of src/func_80064E1C_slps01144.c (func_80064E1C_slps01144) (1.000 masked) [-O2 -G0] (tools/demo_sweep.py)
extern unsigned char *D_8009BFE8_pcpx96084;

/* Psy-Q libpad: sets a register of the serial port and waits a moment. */
int func_8009412C_pcpx96084(void)
{
    volatile int i, j, k; /* j, k unused: retail frame is 16 bytes */

    *(short *)(D_8009BFE8_pcpx96084 + 10) = 0;
    i = 10;
    while (--i != -1) {
    }
    return 0;
}
#endif
