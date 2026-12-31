// VERSION PCPX_96084 tomba 80022F34 40
// FLAGS -O2 -G0
// ASPSX.PCPX_96084 2.34
#if defined(VERSION_PCPX_96084)
extern void func_80023514_pcpx96084(void);
extern void func_800996B4_pcpx96084(int);

/* Stops the area's music and the sound. */
void func_80022F34_pcpx96084(void)
{
    func_80023514_pcpx96084();
    func_800996B4_pcpx96084(0);
}
#endif
