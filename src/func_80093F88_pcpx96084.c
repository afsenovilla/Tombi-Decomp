// VERSION PCPX_96084 tomba 80093F88 140
#if defined(VERSION_PCPX_96084)
// PrePre 8 version: JP C of src/func_80064BEC_slps01144.c (func_80064BEC) (1.000 masked) [-O2 -G0] (tools/demo_sweep.py)
extern void func_800584CC_pcpx96084(void);
extern void func_80064F4C_pcpx96084(void);
extern void func_800584DC_pcpx96084(void);
extern void func_80059C6C_pcpx96084(int);
extern void func_80064D64_pcpx96084(void);
extern void func_80064EF4_pcpx96084(int, int, int, int);
extern int D_8009BFE4_pcpx96084;

/* Psy-Q libetc: starts the BIOS controller driver with the two buffers. */
void func_80093F88_pcpx96084(int a, int b, int c, int d)
{
    func_800584CC_pcpx96084();
    func_80064F4C_pcpx96084();
    func_800584DC_pcpx96084();
    func_80059C6C_pcpx96084(0);
    func_80064D64_pcpx96084();
    func_80064EF4_pcpx96084(a, b, c, d);
    D_8009BFE4_pcpx96084 = 1;
}
#endif
