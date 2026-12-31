// VERSION PCPX_96084 tomba 8002598C 28
// FLAGS -O2 -G0
// ASPSX.PCPX_96084 2.34
#if defined(VERSION_PCPX_96084)
extern int D_800DE0E0[];

/* Adds to a counter of the game state, probably the adventure points. */
void func_8002598C_pcpx96084(int a)
{
    D_800DE0E0[0] += a;
}
#endif
