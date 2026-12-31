// VERSION PCPX_96084 tomba 800308A8 32
// FLAGS -O2 -G0
// ASPSX.PCPX_96084 2.34
#if defined(VERSION_PCPX_96084)
/* Sets the start values of an object that draws a menu. Its exact kind is not certain. */
void func_800308A8_pcpx96084(char *o)
{
    *(short *)(o + 198) = 0x80;
    o[14] = 0;
    *(short *)(o + 32) = 0;
    *(short *)(o + 34) = 0;
    *(short *)(o + 186) = -2;
}
#endif
