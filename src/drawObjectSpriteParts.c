// FUNC 80055cb8 756 MAIN0
// MATCHING 80055cb8 756
// VERSION SCUS_94236 scus94236 8004BAF0 756
#if defined(VERSION_SCUS_94236)
// USA version of PAL main0 80055CB8 (drawObjectSpriteParts.c): PAL C of src/drawObjectSpriteParts.c (0.979 masked), edited (tools/jp_autofix.py edits) [-O2 -G0] (tools/demo_sweep.py)
typedef struct {
    unsigned long tag;
    unsigned char r0, g0, b0, code;
    unsigned short x0, y0;
    unsigned short uv0, clut;
    unsigned short x1, y1;
    unsigned short uv1, tpage;
    unsigned short x2, y2;
    unsigned short uv2, pad2;
    unsigned short x3, y3;
    unsigned short uv3, pad3;
} PolyFT4;

typedef struct {
    unsigned long w0;
    unsigned long w4;
    unsigned short h8;
    unsigned char w, h;
    unsigned short hc;
    signed char dx, dy;
} Ent;

typedef struct {
    char p0[8];
    unsigned short w08;
    char p0a[3];
    unsigned char b0d;
    char p0e;
    signed char b0f;
    char p10[2];
    unsigned short x;
    char p14[2];
    unsigned short y;
    char p18[2];
    short z;
    char p1c[2];
    unsigned short w1e;
    char p20[4];
    unsigned short *anim;
    char p28[0x2e - 0x28];
    unsigned short animFrame;
    char p30[0x3c - 0x30];
    char *tab;
} O;

extern PolyFT4 *NEXT_PRIM;
extern char *CURRENT_OT;
extern void SetSemiTrans(PolyFT4 *, int);

/* Checks if any part of it is on the screen. */
static __inline__ int onscreen(PolyFT4 *p)
{
    if ((*(volatile unsigned short *)&p->y0 < 0xe0 || p->y1 < 0xe0 || p->y2 < 0xe0 || p->y3 < 0xe0) &&
        (p->x0 < 0x140 || p->x1 < 0x140 || p->x2 < 0x140 || p->x3 < 0x140))
        return 1;
    return 0;
}

/* Links a primitive into the drawing list at a given depth. Returns 1 when it is outside the list. */
static __inline__ int addprim(unsigned e, unsigned *a, char *b, int c, int d)
{
    d = ((signed char)d + c) << 2;
    if (d < 0) d = 0;
    d += (int)b;
    if ((unsigned)(d - (int)CURRENT_OT) >= 0xca0) return 1;
    {
        unsigned v = *(unsigned *)d;
        *(unsigned *)d = (unsigned)a;
        *a = v | e;
    }
    return 0;
}

/* The `do {} while (0)` after `z = o->z` is debt: it pins the lh before the OT-insert code (sched2 otherwise puts
   the constant `li a1` first in the join block and reorg steals it into the beqz delay slot; the game has a nop
   there because a trapping load cannot be stolen). The loop note chains the first insn after it to the lh, so the
   inline's tag constant is its first parameter to make that pinned insn the `li` (game: lh, lui a1, lb, lw).
   volatile x3/y3 stores + volatile y0 read fix the onscreen block; addprim as in drawObjectSpriteScaled. */
/* Draws the parts of the object's frame at screen coordinates, mirrored by its facing. */
void drawObjectSpriteParts(O *o)
{
    PolyFT4 *p;
    Ent *e;
    short *h;
    int n;
    int z;

    h = (short *)(o->tab + *o->anim * 4);
    n = h[0];
    e = (Ent *)(*(char * volatile *)&o->tab + h[1]);
    do {
        p = NEXT_PRIM;
        if (o->animFrame & 1) {
            p->x0 = o->x + e->dx;
            p->y0 = o->y + e->dy;
            p->x1 = p->x0 + e->w;
            p->x2 = p->x0;
            p->y1 = p->y0;
        } else {
            p->x0 = o->x - e->dx;
            p->y0 = o->y + e->dy;
            p->x1 = p->x0 - e->w;
            p->x2 = p->x0;
            p->y1 = p->y0;
        }
        p->y2 = p->y0 + e->h;
        *(volatile unsigned short *)&p->x3 = p->x1;
        *(volatile unsigned short *)&p->y3 = p->y2;
        if (onscreen(p)) {
            p->code = 0x2d;
            SetSemiTrans(p, o->b0d >> 7);
            *(unsigned long *)&p->uv0 = e->w0;
            *(unsigned long *)&p->uv1 = e->w4;
            p->uv2 = e->h8;
            p->uv3 = e->hc;
            p->tpage += o->w1e;
            if (o->b0d & 1) {
                p->clut = o->w08;
            }
            z = o->z;
            do {} while (0);
            if (addprim(0x9000000, (unsigned *)p, CURRENT_OT + 0x10, z, o->b0f) == 0) {
                NEXT_PRIM = NEXT_PRIM + 1;
            }
        }
        e++;
    } while (--n != 0);
}
#else
typedef struct {
    unsigned long tag;
    unsigned char r0, g0, b0, code;
    unsigned short x0, y0;
    unsigned short uv0, clut;
    unsigned short x1, y1;
    unsigned short uv1, tpage;
    unsigned short x2, y2;
    unsigned short uv2, pad2;
    unsigned short x3, y3;
    unsigned short uv3, pad3;
} PolyFT4;

typedef struct {
    unsigned long w0;
    unsigned long w4;
    unsigned short h8;
    unsigned char w, h;
    unsigned short hc;
    signed char dx, dy;
} Ent;

typedef struct {
    char p0[8];
    unsigned short w08;
    char p0a[3];
    unsigned char b0d;
    char p0e;
    signed char b0f;
    char p10[2];
    unsigned short x;
    char p14[2];
    unsigned short y;
    char p18[2];
    short z;
    char p1c[2];
    unsigned short w1e;
    char p20[4];
    unsigned short *anim;
    char p28[0x2e - 0x28];
    unsigned short animFrame;
    char p30[0x3c - 0x30];
    char *tab;
} O;

extern PolyFT4 *NEXT_PRIM;
extern char *CURRENT_OT;
extern void SetSemiTrans(PolyFT4 *, int);

/* Checks if any part of it is on the screen. */
static __inline__ int onscreen(PolyFT4 *p)
{
    if ((*(volatile unsigned short *)&p->y0 < 0x100 || p->y1 < 0x100 || p->y2 < 0x100 || p->y3 < 0x100) &&
        (p->x0 < 0x140 || p->x1 < 0x140 || p->x2 < 0x140 || p->x3 < 0x140))
        return 1;
    return 0;
}

/* Links a primitive into the drawing list at a given depth. Returns 1 when it is outside the list. */
static __inline__ int addprim(unsigned e, unsigned *a, char *b, int c, int d)
{
    d = ((signed char)d + c) << 2;
    if (d < 0) d = 0;
    d += (int)b;
    if ((unsigned)(d - (int)CURRENT_OT) >= 0xca0) return 1;
    {
        unsigned v = *(unsigned *)d;
        *(unsigned *)d = (unsigned)a;
        *a = v | e;
    }
    return 0;
}

/* The `do {} while (0)` after `z = o->z` is debt: it pins the lh before the OT-insert code (sched2 otherwise puts
   the constant `li a1` first in the join block and reorg steals it into the beqz delay slot; the game has a nop
   there because a trapping load cannot be stolen). The loop note chains the first insn after it to the lh, so the
   inline's tag constant is its first parameter to make that pinned insn the `li` (game: lh, lui a1, lb, lw).
   volatile x3/y3 stores + volatile y0 read fix the onscreen block; addprim as in drawObjectSpriteScaled. */
/* Draws the parts of the object's frame at screen coordinates, mirrored by its facing. */
void drawObjectSpriteParts(O *o)
{
    PolyFT4 *p;
    Ent *e;
    short *h;
    int n;
    int z;

    h = (short *)(o->tab + *o->anim * 4);
    n = h[0];
    e = (Ent *)(*(char * volatile *)&o->tab + h[1]);
    do {
        p = NEXT_PRIM;
        if (o->animFrame & 1) {
            p->x0 = o->x + e->dx;
            p->y0 = o->y + e->dy;
            p->x1 = p->x0 + e->w;
            p->x2 = p->x0;
            p->y1 = p->y0;
        } else {
            p->x0 = o->x - e->dx;
            p->y0 = o->y + e->dy;
            p->x1 = p->x0 - e->w;
            p->x2 = p->x0;
            p->y1 = p->y0;
        }
        p->y2 = p->y0 + e->h;
        *(volatile unsigned short *)&p->x3 = p->x1;
        *(volatile unsigned short *)&p->y3 = p->y2;
        if (onscreen(p)) {
            p->code = 0x2d;
            SetSemiTrans(p, o->b0d >> 7);
            *(unsigned long *)&p->uv0 = e->w0;
            *(unsigned long *)&p->uv1 = e->w4;
            p->uv2 = e->h8;
            p->uv3 = e->hc;
            p->tpage += o->w1e;
            if (o->b0d & 1) {
                p->clut = o->w08;
            }
            z = o->z;
            do {} while (0);
            if (addprim(0x9000000, (unsigned *)p, CURRENT_OT + 0x10, z, o->b0f) == 0) {
                NEXT_PRIM = NEXT_PRIM + 1;
            }
        }
        e++;
    } while (--n != 0);
}
#endif
