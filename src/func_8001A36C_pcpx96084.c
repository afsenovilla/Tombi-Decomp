// VERSION PCPX_96084 tomba 8001A36C 124
// FLAGS -O2 -G0
// ASPSX.PCPX_96084 2.34
#if defined(VERSION_PCPX_96084)
// PrePre 8 object allocator, the shape of PAL allocObjectLayer7 (src/allocObjectLayer7.c): count at scratchpad
// 0x2C6, free list pointer at 0x2E8; the axis swap flag is the halfword at 0x1F800128. The empty array gives the
// 8-byte frame of the original.
extern short D_1F8002C6;
extern int *D_1F8002E8;
extern short D_1F800128;

/* Takes an object from the layer 7 pool. Returns 0 when it is empty. */
int func_8001A36C_pcpx96084(void)
{
    char pad[0];
    int r;
    int *p;
    if (D_1F8002C6 > 0) {
        D_1F8002C6 = D_1F8002C6 - 1;
        p = D_1F8002E8;
        D_1F8002E8 = p + 1;
        r = *p;
        if (D_1F800128 == 0) {
            *(int *)(r + 0x40) = r + 0x10;
            *(int *)(r + 0x44) = r + 0x18;
        } else {
            *(int *)(r + 0x44) = r + 0x10;
            *(int *)(r + 0x40) = r + 0x18;
        }
        return r;
    }
    return 0;
}
#endif
