// FUNC 80123648 168 X000
// MATCHING 80123648 168
// probably: dispatchAreaItemUpdate area 0: allocates a layer 5 type 7 object with subtype c at the record q, parent p (+0x94), width from p+0xb6
// VERSION SLPM_80165 slpm80165 8003BCCC 156
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x000 80123648 (a00SpawnL5Type7Child.c): subtype always 0 (no third argument).
#include "raw7.h"
extern char *allocObjectLayer5();

/* Creates a layer 5 type 7 object linked to its parent. */
void a00SpawnL5Type7Child(char *p, char *q)
{
    char *o = allocObjectLayer5();
    if (o != 0) {
        U8(o, 0) = 4;
        U8(o, 2) = 7;
        U8(o, 3) = 0;
        U8(o, 0xc) = 0;
        *(signed char *)&U8(o, 0xf) = -10;
        S16(o, 0x2e) = 0;
        *(int *)(o + 0x10) = *(short *)(q + 2) << 16;
        *(int *)(o + 0x14) = *(short *)(q + 6) << 16;
        *(int *)(o + 0x18) = *(short *)(q + 10) << 16;
        *(int *)(o + 0x94) = (int)p;
        S16(o, 0xb4) = *(unsigned short *)(p + 0xb6);
    }
}
#else
#include "raw7.h"
extern char *allocObjectLayer5();

/* Creates a layer 5 type 7 object linked to its parent. */
void a00SpawnL5Type7Child(char *p, char *q, int c)
{
    char *o = allocObjectLayer5();
    if (o != 0) {
        U8(o, 0) = 4;
        U8(o, 2) = 7;
        U8(o, 3) = c;
        U8(o, 0xc) = 0;
        *(signed char *)&U8(o, 0xf) = -10;
        S16(o, 0x2e) = 0;
        *(int *)(o + 0x10) = *(short *)(q + 2) << 16;
        *(int *)(o + 0x14) = *(short *)(q + 6) << 16;
        *(int *)(o + 0x18) = *(short *)(q + 10) << 16;
        *(int *)(o + 0x94) = (int)p;
        S16(o, 0xb4) = *(unsigned short *)(p + 0xb6);
    }
}
#endif
