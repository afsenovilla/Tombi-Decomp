// FUNC 8004fcc0 172 MAIN0
// MATCHING 8004fcc0 172
// VERSION SLPM_80165 slpm80165 8003F734 172
// VERSION SLPS_01144 slps01144 80043348 172
// VERSION SCUS_94236 scus94236 80045AF8 172
#if defined(VERSION_SLPM_80165)
// Demo version of PAL main0 8004FCC0 (isQuadOnScreen.c): screen bounds 0xf0/0x140 inclusive (PAL < 0x100 / < 0x140).
typedef struct {
    char pad[8];
    unsigned short w8, wa, pad1[2], w10, w12, pad2[2], w18, w1a, pad3[2], w20, w22;
} Q;

/* Tells whether any corner of a four-point primitive falls inside the screen. */
int isQuadOnScreen(Q *o)
{
    if (o->wa < 0xf1 || o->w12 < 0xf1 || o->w1a < 0xf1 || o->w22 < 0xf1) {
        if (o->w8 < 0x141 || o->w10 < 0x141 || o->w18 < 0x141 || o->w20 < 0x141)
            return 1;
    }
    return 0;
}
#elif defined(VERSION_SLPS_01144)
typedef struct {
    char pad[8];
    unsigned short w8, wa, pad1[2], w10, w12, pad2[2], w18, w1a, pad3[2], w20, w22;
} Q;

/* Tells whether any corner of a four-point primitive falls inside the screen. */
int func_80043348_slps01144(Q *o)
{
    if (o->wa < 0xf1 || o->w12 < 0xf1 || o->w1a < 0xf1 || o->w22 < 0xf1) {
        if (o->w8 < 0x141 || o->w10 < 0x141 || o->w18 < 0x141 || o->w20 < 0x141)
            return 1;
    }
    return 0;
}
#elif defined(VERSION_SCUS_94236)
// USA version of PAL main0 8004FCC0 (isQuadOnScreen.c): PAL C of src/isQuadOnScreen.c (0.907 masked), edited (tools/jp_autofix.py edits) [-O2 -G0] (tools/demo_sweep.py)
typedef struct {
    char pad[8];
    unsigned short w8, wa, pad1[2], w10, w12, pad2[2], w18, w1a, pad3[2], w20, w22;
} Q;

/* Tells whether any corner of a four-point primitive falls inside the screen. */
int isQuadOnScreen(Q *o)
{
    if (o->wa < 0xe0 || o->w12 < 0xe0 || o->w1a < 0xe0 || o->w22 < 0xe0) {
        if (o->w8 < 0x140 || o->w10 < 0x140 || o->w18 < 0x140 || o->w20 < 0x140)
            return 1;
    }
    return 0;
}
#else
typedef struct {
    char pad[8];
    unsigned short w8, wa, pad1[2], w10, w12, pad2[2], w18, w1a, pad3[2], w20, w22;
} Q;

/* Tells whether any corner of a four-point primitive falls inside the screen. */
int isQuadOnScreen(Q *o)
{
    if (o->wa < 0x100 || o->w12 < 0x100 || o->w1a < 0x100 || o->w22 < 0x100) {
        if (o->w8 < 0x140 || o->w10 < 0x140 || o->w18 < 0x140 || o->w20 < 0x140)
            return 1;
    }
    return 0;
}
#endif
