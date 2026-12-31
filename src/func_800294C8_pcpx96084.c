// VERSION PCPX_96084 tomba 800294C8 32
#if defined(VERSION_PCPX_96084)
// PrePre 8 version: JP C of src/func_80022B00_slps01144.c (func_80022B00_slps01144) (1.000 masked) [-O2 -G0] (tools/demo_sweep.py)
/* Subtracts and does not go below zero. */
unsigned char func_800294C8_pcpx96084(unsigned char a, unsigned char b)
{
    unsigned char r;
    int d = a - b;

    r = d;
    if (d < 0) {
        r = 0;
    }
    return r;
}
#endif
