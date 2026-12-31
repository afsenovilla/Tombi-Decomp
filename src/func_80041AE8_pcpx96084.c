// VERSION PCPX_96084 tomba 80041AE8 152
// FLAGS -O2 -G0
// ASPSX.PCPX_96084 2.34
#if defined(VERSION_PCPX_96084)
extern unsigned short D_800DE760;

/* Sets one of eight directions by the direction buttons. */
void func_80041AE8_pcpx96084(char *o)
{
    unsigned short f = *(unsigned short *)(o + 46) & 7;
    *(unsigned short *)(o + 46) = f;
    if (D_800DE760 & 0x1000) {
        if (D_800DE760 & 0x2000) *(short *)(o + 46) = 1;
        else if (D_800DE760 & 0x8000) *(short *)(o + 46) = 3;
        else *(short *)(o + 46) = 2;
    } else if (D_800DE760 & 0x4000) {
        if (D_800DE760 & 0x2000) *(short *)(o + 46) = 7;
        else if (D_800DE760 & 0x8000) *(short *)(o + 46) = 5;
        else *(short *)(o + 46) = 6;
    } else if (D_800DE760 & 0x8000) {
        *(short *)(o + 46) = 4;
    } else if (D_800DE760 & 0x2000) {
        *(short *)(o + 46) = 0;
    } else {
        *(unsigned short *)(o + 46) = f | 8;
    }
}
#endif
