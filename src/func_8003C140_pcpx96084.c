// VERSION PCPX_96084 tomba 8003C140 20
// FLAGS -O2 -G0
// ASPSX.PCPX_96084 2.34
#if defined(VERSION_PCPX_96084)
/* Clears the collision box of the object. */
void func_8003C140_pcpx96084(char *o)
{
    *(short *)(o + 0x6c) = 0;
    *(short *)(o + 0x6e) = 0;
    *(short *)(o + 0x70) = 0;
    *(short *)(o + 0x72) = 0;
}
#endif
