// VERSION PCPX_96084 tomba 8001EA60 16
// FLAGS -O2 -G0
// ASPSX.PCPX_96084 2.34
#if defined(VERSION_PCPX_96084)
/* Sets the position and the colour of the debug text. */
void func_8001EA60_pcpx96084(char *o, int a, int b, int c)
{
    *(short *)(o + 36) = a;
    *(short *)(o + 38) = b;
    *(short *)(o + 40) = c;
}
#endif
