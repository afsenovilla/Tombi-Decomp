// VERSION PCPX_96084 tomba 800170FC 56
// FLAGS -O2 -G0
// ASPSX.PCPX_96084 2.34
#if defined(VERSION_PCPX_96084)
extern short D_800E51A4;
extern short D_800E5198;
extern short D_800CCCDC;
extern char D_800E2B28;
extern short D_1F8002AA;
extern short D_1F800126;

/* Clears a group of state variables of the game start. Their meaning is not certain. */
void func_800170FC_pcpx96084(void)
{
    D_800E51A4 = 0;
    D_800E5198 = 0;
    D_800CCCDC = 0;
    D_1F8002AA = 0;
    D_800E2B28 = 0;
    D_1F800126 = 0;
}
#endif
