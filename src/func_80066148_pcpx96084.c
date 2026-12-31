// VERSION PCPX_96084 tomba 80066148 16
// FLAGS -O2 -G0
// ASPSX.PCPX_96084 2.34
#if defined(VERSION_PCPX_96084)
/* Sets the X, Y and Z of the position. */
void func_80066148_pcpx96084(char *o, int a, int b, int c)
{
    *(short *)(o + 10) = a;
    *(short *)(o + 12) = b;
    *(short *)(o + 14) = c;
}
#endif
