// FUNC 80045684 380 MAIN0
// MATCHING 80045684 380
// VERSION SLPS_01144 slps01144 80050A5C 380
// VERSION SLPM_80165 slpm80165 8004B78C 360
#if defined(VERSION_SLPS_01144)
// Japanese version of PAL main0 80045684 (playerTouchCat2Type0E.c): 228 -> 212.
extern short pushObjectOutOfObjectBoxA(unsigned char *, unsigned char *);
extern void spawnImpactEffect(int, int, int, int);
extern short LIST_COUNTER;

#define U(p, o) (*(unsigned short *)((p) + (o)))
#define S(p, o) (*(short *)((p) + (o)))

/* Checks if the two collision boxes overlap. */
static __inline__ short HIT(unsigned char *a, unsigned char *b)
{
    if ((unsigned short)(U(*(unsigned char **)(a + 0x44), 2) - U(*(unsigned char **)(b + 0x44), 2) + 0x2d) >= 0x5b)
        return 0;
    if ((unsigned short)(U(*(unsigned char **)(a + 0x40), 2) - U(*(unsigned char **)(b + 0x40), 2) + (U(a, 0x6c) + U(b, 0x6c))) > S(a, 0x6e) + S(b, 0x6e))
        return 0;
    if ((unsigned short)(U(a, 0x16) - U(b, 0x16) + (U(a, 0x70) + U(b, 0x70))) > S(a, 0x72) + S(b, 0x72))
        return 0;
    return 1;
}

/* Player contact with category 2 type 0xE (chest): pushes the player out, or opens it with an impact when
 * they are striking it. */
void playerTouchCat2Type0E(unsigned char *a, unsigned char *b)
{
    short r;
    int h;
    if (b[0] & 2) {
        h = HIT(a, b);
        if (h) {
            b[0] = 2;
            b[4] = 2;
            b[5] = 7;
        }
    } else {
        r = pushObjectOutOfObjectBoxA(a, b);
        if (r != 0 && r == 1 && a[0xac] == 1 && b[0] != 3) {
            b[0] = 6;
            b[4] = 2;
            b[5] = 0;
            *(unsigned char **)(a + 0xd4) = b;
            a[0xac] = 2;
            spawnImpactEffect(2, S(a, 0x12), S(a, 0x16), S(a, 0x1a));
            LIST_COUNTER = 0;
        }
    }
}
#elif defined(VERSION_SLPM_80165)
// Demo version of PAL main0 80045684 (playerTouchCat2Type0E.c): hit step 2 (PAL 7), no b[0] != 3 test, attached object at
// +0xd0 (PAL +0xe4).
extern short pushObjectOutOfObjectBoxA(unsigned char *, unsigned char *);
extern void spawnImpactEffect(int, int, int, int);
extern short LIST_COUNTER;

#define U(p, o) (*(unsigned short *)((p) + (o)))
#define S(p, o) (*(short *)((p) + (o)))

/* Checks if the two collision boxes overlap. */
static __inline__ short HIT(unsigned char *a, unsigned char *b)
{
    if ((unsigned short)(U(*(unsigned char **)(a + 0x44), 2) - U(*(unsigned char **)(b + 0x44), 2) + 0x2d) >= 0x5b)
        return 0;
    if ((unsigned short)(U(*(unsigned char **)(a + 0x40), 2) - U(*(unsigned char **)(b + 0x40), 2) + (U(a, 0x6c) + U(b, 0x6c))) > S(a, 0x6e) + S(b, 0x6e))
        return 0;
    if ((unsigned short)(U(a, 0x16) - U(b, 0x16) + (U(a, 0x70) + U(b, 0x70))) > S(a, 0x72) + S(b, 0x72))
        return 0;
    return 1;
}

/* Player contact with category 2 type 0xE (chest): pushes the player out, or opens it with an impact when
 * they are striking it. */
void playerTouchCat2Type0E(unsigned char *a, unsigned char *b)
{
    short r;
    int h;
    if (b[0] & 2) {
        h = HIT(a, b);
        if (h) {
            b[0] = 2;
            b[4] = 2;
            b[5] = 2;
        }
    } else {
        r = pushObjectOutOfObjectBoxA(a, b);
        if (r != 0 && r == 1 && a[0xac] == 1) {
            b[0] = 6;
            b[4] = 2;
            b[5] = 0;
            *(unsigned char **)(a + 0xd0) = b;
            a[0xac] = 2;
            spawnImpactEffect(2, S(a, 0x12), S(a, 0x16), S(a, 0x1a));
            LIST_COUNTER = 0;
        }
    }
}
#else
extern short pushObjectOutOfObjectBoxA(unsigned char *, unsigned char *);
extern void spawnImpactEffect(int, int, int, int);
extern short LIST_COUNTER;

#define U(p, o) (*(unsigned short *)((p) + (o)))
#define S(p, o) (*(short *)((p) + (o)))

/* Checks if the two collision boxes overlap. */
static __inline__ short HIT(unsigned char *a, unsigned char *b)
{
    if ((unsigned short)(U(*(unsigned char **)(a + 0x44), 2) - U(*(unsigned char **)(b + 0x44), 2) + 0x2d) >= 0x5b)
        return 0;
    if ((unsigned short)(U(*(unsigned char **)(a + 0x40), 2) - U(*(unsigned char **)(b + 0x40), 2) + (U(a, 0x6c) + U(b, 0x6c))) > S(a, 0x6e) + S(b, 0x6e))
        return 0;
    if ((unsigned short)(U(a, 0x16) - U(b, 0x16) + (U(a, 0x70) + U(b, 0x70))) > S(a, 0x72) + S(b, 0x72))
        return 0;
    return 1;
}

/* Player contact with category 2 type 0xE (chest): pushes the player out, or opens it with an impact when
 * they are striking it. */
void playerTouchCat2Type0E(unsigned char *a, unsigned char *b)
{
    short r;
    int h;
    if (b[0] & 2) {
        h = HIT(a, b);
        if (h) {
            b[0] = 2;
            b[4] = 2;
            b[5] = 7;
        }
    } else {
        r = pushObjectOutOfObjectBoxA(a, b);
        if (r != 0 && r == 1 && a[0xac] == 1 && b[0] != 3) {
            b[0] = 6;
            b[4] = 2;
            b[5] = 0;
            *(unsigned char **)(a + 0xe4) = b;
            a[0xac] = 2;
            spawnImpactEffect(2, S(a, 0x12), S(a, 0x16), S(a, 0x1a));
            LIST_COUNTER = 0;
        }
    }
}
#endif
