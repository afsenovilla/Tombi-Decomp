// FUNC 80125984 164 X000
// MATCHING 80125984 164
// VERSION SLPM_80165 x00 8011BC38 200
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x000 80125984 (weaponHitCat4Type02.c): also flags the target, spawns a hit effect and plays sound 5;
// no type 10 exception.
#include "raw7.h"
extern short boxesOverlapSigned(char *, char *);
extern void resolveHitResultA(char *, char *);
extern short LIST_COUNTER;
extern void func_80020054(int, int, int, int);
extern void func_8001E3D8(int);

/* Handles a weapon hitting a category 4 type 2 object, which reacts by the side of the hit. */
void weaponHitCat4Type02(char *a, char *b)
{
    if (S32(b, 0x94) == 0 && boxesOverlapSigned(a, b) >= 0) {
        resolveHitResultA(a, b);
        U8(b, 0x68) = 1;
        func_80020054(1, *(short *)(a + 0x12), *(short *)(a + 0x16), *(short *)(a + 0x1a));
        if (U8(a, 2) != 1) {
            unsigned short x = U16(a, 0x2e);
            U16(b, 0x2e) = x < 4 ? x & 1 : 3;
            func_8001E3D8(5);
        } else {
            U16(b, 0x2e) = U16(a, 0x2e) & 1;
        }
        LIST_COUNTER = 0;
    }
}
#else
#include "raw7.h"
extern short boxesOverlapSigned(char *, char *);
extern void resolveHitResultA(char *, char *);
extern short LIST_COUNTER;

/* Handles a weapon hitting a category 4 type 2 object, which reacts by the side of the hit. */
void weaponHitCat4Type02(char *a, char *b)
{
    if (S32(b, 0x94) == 0 && boxesOverlapSigned(a, b) >= 0) {
        unsigned short v;
        resolveHitResultA(a, b);
        if (U8(a, 2) != 10) {
            if (U8(a, 2) != 1) {
                unsigned short x = U16(a, 0x2e);
                v = x < 4 ? x & 1 : 3;
            } else {
                v = U16(a, 0x2e) & 1;
            }
            U16(b, 0x2e) = v;
            LIST_COUNTER = 0;
        }
    }
}
#endif
