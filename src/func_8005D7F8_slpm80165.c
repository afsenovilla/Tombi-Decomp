// VERSION SLPM_80165 slpm80165 8005D7F8 140
#if defined(VERSION_SLPM_80165)
// Demo version: JP C of src/func_80064BEC_slps01144.c (func_80064BEC) (1.000 masked) [-O2 -G0] (tools/demo_sweep.py)
extern void func_800584CC_slpm80165(void);
extern void func_80064F4C_slpm80165(void);
extern void func_800584DC_slpm80165(void);
extern void func_80059C6C_slpm80165(int);
extern void func_80064D64_slpm80165(void);
extern void func_80064EF4_slpm80165(int, int, int, int);
extern int D_8009BFE4_slpm80165;

/* Psy-Q libetc: starts the BIOS controller driver with the two buffers. */
void func_8005D7F8_slpm80165(int a, int b, int c, int d)
{
    func_800584CC_slpm80165();
    func_80064F4C_slpm80165();
    func_800584DC_slpm80165();
    func_80059C6C_slpm80165(0);
    func_80064D64_slpm80165();
    func_80064EF4_slpm80165(a, b, c, d);
    D_8009BFE4_slpm80165 = 1;
}
#endif
