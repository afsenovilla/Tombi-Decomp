// VERSION PCPX_96084 tomba 80023560 28
// FLAGS -O2 -G0
// ASPSX.PCPX_96084 2.34
#if defined(VERSION_PCPX_96084)
extern int D_800C8260;
extern int D_800C8264;

/* Starts to lower the volume of the music until it is silent. */
void func_80023560_pcpx96084(void)
{
    D_800C8260 = 0;
    D_800C8264 = 1;
}
#endif
