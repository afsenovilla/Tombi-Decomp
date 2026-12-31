// FUNC 80016fc0 124 MAIN0
// MATCHING 80016fc0 124
// VERSION SLPM_80165 slpm80165 80015C18 124
// VERSION PCPX_96084 tomba 800175DC 124
// Ported from psx_tomba (task.c, compactOrderingTable); MIT licence of the original project.
// ASPSX.PCPX_96084 2.34
#if defined(VERSION_SLPM_80165)
// Demo version of PAL main0 80016FC0 (compactOrderingTable.c): ordering table length 0x807 (PAL 0x327).
// Ported from psx_tomba (task.c, compactOrderingTable); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "game.h"


/* Relinks an ordering table so that it skips its empty entries, which makes the GPU's walk shorter. */
void compactOrderingTable(u_long* ot)
{
    s32     n;
    u_long* p;
    u_long* hole;
    u_long* next;
    u_long  val;
    u_long  cur;
    u_long  prev;
    int     differs;

    n = 0x807;
    hole = (u_long*)(((u_long)ot) & 0xFFFFFF);
    p = hole;

loop1:
    val = *p;
    prev = (u_long)(p - 1);
    if ((*p) == prev) {
        goto found;
    }
    val = (n--) == 0;
    if (val) {
        return;
    }
    p--;
    goto loop1;

found:
    hole = p;
    if ((n--) == 0) {
        return;
    }
    p++;
    p--;
    p--;

loop2:
    val = *p;
    cur = val;
    prev = (u_long)(p - 1);
    differs = cur != prev;
    next = (u_long*)val;
    if (differs) {
        goto link;
    }
    if ((n--) == 0) {
        return;
    }
    p = next;
    goto loop2;

link:
    *hole = (u_long)p;
    prev = (n--) == 0;
    if (prev) {
        return;
    }
    p--;
    goto loop1;
}
#else
#define SKIP_ASM
#include "common.h"
#include "game.h"


/* Relinks an ordering table so that it skips its empty entries, which makes the GPU's walk shorter. */
void compactOrderingTable(u_long* ot)
{
    s32     n;
    u_long* p;
    u_long* hole;
    u_long* next;
    u_long  val;
    u_long  cur;
    u_long  prev;
    int     differs;

    n = 0x327;
    hole = (u_long*)(((u_long)ot) & 0xFFFFFF);
    p = hole;

loop1:
    val = *p;
    prev = (u_long)(p - 1);
    if ((*p) == prev) {
        goto found;
    }
    val = (n--) == 0;
    if (val) {
        return;
    }
    p--;
    goto loop1;

found:
    hole = p;
    if ((n--) == 0) {
        return;
    }
    p++;
    p--;
    p--;

loop2:
    val = *p;
    cur = val;
    prev = (u_long)(p - 1);
    differs = cur != prev;
    next = (u_long*)val;
    if (differs) {
        goto link;
    }
    if ((n--) == 0) {
        return;
    }
    p = next;
    goto loop2;

link:
    *hole = (u_long)p;
    prev = (n--) == 0;
    if (prev) {
        return;
    }
    p--;
    goto loop1;
}
#endif
