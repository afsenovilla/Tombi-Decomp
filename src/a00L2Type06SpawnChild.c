// FUNC 80119584 112 X000
// MATCHING 80119584 112
// VERSION PCPX_96084 tomba 80031C60 112
// ASPSX.PCPX_96084 2.34
extern char *ObjAlloc();

/* Creates one of the drops (pool type 8, updateBubbleDroplet) that the heap of purple balls of area 0
 * (updateA00L2Type06) gives off when it is hit. */
void a00L2Type06SpawnChild(int a, int x, int y, int z)
{
    char *p = ObjAlloc();
    if (p != 0) {
        p[0] = 1;
        p[2] = 8;
        *(int *)(p + 0x10) = x << 16;
        *(int *)(p + 0x14) = y << 16;
        *(int *)(p + 0x18) = z << 16;
    }
}
