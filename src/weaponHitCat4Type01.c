// FUNC 80125a28 132 X000
// MATCHING 80125a28 132
// VERSION SLPM_80165 x00 8011BD00 160
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x000 80125A28 (weaponHitCat4Type01.c): no second hit test; spawns a hit effect and plays sound 5.
extern short boxesOverlapSideB();
extern int resolveHitResultA(int, int);

extern void func_80020054(int, int, int, int);
extern void func_8001E3D8(int);

/* Handles a weapon hitting a category 4 type 1 object, which reacts by the part that was hit. */
void weaponHitCat4Type01(char *a, char *b)
{
    char *t;
    unsigned short u;
    if (boxesOverlapSideB(a, b) >= 0) {
        t = b;
        if (*(unsigned short *)(b + 0x2c) != 0)
            t = *(char **)(b + 0x28);
        *(unsigned short *)(t + 0x2e) = *(unsigned short *)(a + 0x2e) & 1;
        u = *(unsigned short *)(b + 0x2c);
        t[0x68] = 1;
        t[0x6b] = u;
        func_80020054(1, *(short *)(a + 0x12), *(short *)(a + 0x16), *(short *)(a + 0x1a));
        if (a[2] != 1)
            func_8001E3D8(5);
    }
}
#else
extern short boxesOverlapSideB();
extern int resolveHitResultA(int, int);

/* Handles a weapon hitting a category 4 type 1 object, which reacts by the part that was hit. */
void weaponHitCat4Type01(char *a, char *b)
{
    char *t;
    unsigned short u;
    if (boxesOverlapSideB() >= 0 && resolveHitResultA((int)a, (int)b) != 0) {
        t = b;
        if (*(unsigned short *)(b + 0x2c) != 0)
            t = *(char **)(b + 0x28);
        *(unsigned short *)(t + 0x2e) = *(unsigned short *)(a + 0x2e) & 1;
        u = *(unsigned short *)(b + 0x2c);
        t[0x68] = 1;
        t[0x6b] = u;
    }
}
#endif
