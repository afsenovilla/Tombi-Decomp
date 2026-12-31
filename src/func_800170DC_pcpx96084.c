// VERSION PCPX_96084 tomba 800170DC 32
// FLAGS -O2 -G0
// ASPSX.PCPX_96084 2.34
#if defined(VERSION_PCPX_96084)
extern short D_800E5C30;
extern short D_800E6154;
extern short D_800CCCDC;

/* Stores two words of a job and marks it as not done. What they hold is not certain. */
void func_800170DC_pcpx96084(int a, int b)
{
    D_800E5C30 = a;
    D_800E6154 = b;
    D_800CCCDC = 0;
}
#endif
