// FUNC 8001f96c 116 MAIN0
// MATCHING 8001f96c 116
// VERSION PCPX_96084 tomba 80017C14 116
// ASPSX.PCPX_96084 2.34
#include "raw7.h"
extern char *ObjAlloc();

/* Spawns an impact effect of the given kind at a position. */
void spawnImpactEffect(int a, int b, int c, int d)
{
    char *o = ObjAlloc();
    if (o != 0) {
        U8(o, 0) = 1;
        U8(o, 2) = 0xf;
        U8(o, 3) = a;
        S16(o, 0x12) = b;
        S16(o, 0x16) = c;
        S16(o, 0x1a) = d;
    }
}
