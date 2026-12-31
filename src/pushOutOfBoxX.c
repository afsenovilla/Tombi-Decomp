// FUNC 80043c74 268 MAIN0
// MATCHING 80043c74 268
// VERSION PCPX_96084 tomba 8006A348 268
// ASPSX.PCPX_96084 2.34
#if defined(VERSION_PCPX_96084)
// PrePre 8 version of PAL main0 80043C74 (pushOutOfBoxX.c): PAL C of src/pushOutOfBoxX.c (0.955 masked), edited (tools/jp_autofix.py edits) [-O2 -G0] (tools/demo_sweep.py)
typedef struct { char p0[2]; unsigned short s2; } H;
typedef struct {
    char p0[0x16]; unsigned short s16;
    char p1[0x40 - 0x18]; H *h40; H *h44;
    char p2[0x6c - 0x48]; unsigned short s6c; short s6e; unsigned short s70; short s72;
    char p3[0xa2 - 0x74]; char ba6;
} TO;

/* Body of the function, written as an inline copy. */
static __inline__ int f(TO *a, TO *b)
{
    short d; short w; short t; short e0; short e1;
    if ((unsigned short)(a->h44->s2 - b->h44->s2 + 0x2d) >= 0x5b) return 0;
    d = a->h40->s2 - b->h40->s2;
    w = b->s6c + a->s6c;
    e0 = b->s6e; e1 = a->s6e;
    if ((unsigned short)(d + w) > e0 + e1) return 0;
    if ((unsigned short)(a->s16 - b->s16 + (b->s70 + a->s70)) > a->s72 + b->s72) return 0;
    if ((d << 16) < 0) t = -w;
    else t = (e0 - b->s6c) + (e1 - a->s6c);
    a->h40->s2 = b->h40->s2 + t;
    if ((t << 16) < 0) a->ba6 = 2; else a->ba6 = 3;
    return 2;
}

/* Moves an object horizontally out of another one's box. */
int pushOutOfBoxX(TO *a, TO *b)
{
    return f(a, b);
}
#else
typedef struct { char p0[2]; unsigned short s2; } H;
typedef struct {
    char p0[0x16]; unsigned short s16;
    char p1[0x40 - 0x18]; H *h40; H *h44;
    char p2[0x6c - 0x48]; unsigned short s6c; short s6e; unsigned short s70; short s72;
    char p3[0xa6 - 0x74]; char ba6;
} TO;

/* Body of the function, written as an inline copy. */
static __inline__ int f(TO *a, TO *b)
{
    short d; short w; short t; short e0; short e1;
    if ((unsigned short)(a->h44->s2 - b->h44->s2 + 0x2d) >= 0x5b) return 0;
    d = a->h40->s2 - b->h40->s2;
    w = b->s6c + a->s6c;
    e0 = b->s6e; e1 = a->s6e;
    if ((unsigned short)(d + w) > e0 + e1) return 0;
    if ((unsigned short)(a->s16 - b->s16 + (b->s70 + a->s70)) > a->s72 + b->s72) return 0;
    if ((d << 16) < 0) t = -w;
    else t = (e0 - b->s6c) + (e1 - a->s6c);
    a->h40->s2 = b->h40->s2 + t;
    if ((t << 16) < 0) a->ba6 = 2; else a->ba6 = 3;
    return 2;
}

/* Moves an object horizontally out of another one's box. */
int pushOutOfBoxX(TO *a, TO *b)
{
    return f(a, b);
}
#endif
