// VERSION PCPX_96084 tomba 80025A80 20
// FLAGS -O2 -G0
// ASPSX.PCPX_96084 2.34
#if defined(VERSION_PCPX_96084)
extern unsigned char D_800E6144[];

/* Sets one of the three values of func_80025A30. */
void func_80025A80_pcpx96084(int i, int v)
{
    D_800E6144[i] = v;
}
#endif
