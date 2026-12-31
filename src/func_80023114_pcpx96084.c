// VERSION PCPX_96084 tomba 80023114 40
// FLAGS -O2 -G0
// ASPSX.PCPX_96084 2.34
#if defined(VERSION_PCPX_96084)
extern short SsUtKeyOffV(short);

/* Turns off a voice. */
short func_80023114_pcpx96084(short v)
{
    return SsUtKeyOffV(v);
}
#endif
