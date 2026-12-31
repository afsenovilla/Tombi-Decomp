// VERSION SLPM_80165 x00 8010D6D0 128
#if defined(VERSION_SLPM_80165)
// Demo-only helper: on the first step, picks the area/subtype animation from D_8010F380.
extern unsigned short D_8009A810;
extern void **D_8010F380[];
extern void ObjCullRegister(unsigned char *);
extern void AnimLoadDuration(unsigned char *);
void func_8010D6D0_slpm80165(unsigned char *o)
{
    ObjCullRegister(o);
    if (o[5] == 0) {
        o[5] = o[5] + 1;
        *(short *)(o + 0xac) = 1;
        *(void **)(o + 0x24) = D_8010F380[D_8009A810 * 4 + (o[0xc] & 0x7f)][1];
        AnimLoadDuration(o);
    }
}
#endif
