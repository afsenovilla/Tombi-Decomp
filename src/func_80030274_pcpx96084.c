// VERSION PCPX_96084 tomba 80030274 60
// FLAGS -O2 -G0
// ASPSX.PCPX_96084 2.34
#if defined(VERSION_PCPX_96084)
extern int func_800302B0(void *, short, short, short, int);

/* Calls func_800302B0 with its last argument set to 1. */
int func_80030274_pcpx96084(void *o, short a, short b, short c)
{
    return func_800302B0(o, a, b, c, 1);
}
#endif
