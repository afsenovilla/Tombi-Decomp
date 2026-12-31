// FUNC 800595f4 308 MAIN0
// MATCHING 800595f4 308
// FLAGS -O2 -G0 -fno-strength-reduce
typedef struct { unsigned tag; unsigned char r0, g0, b0, code; short x0, y0; unsigned char u0, v0; unsigned short clut; short w, h; } SPRT;
typedef struct { char pad[0x18]; char *data; } A;
typedef struct { unsigned short clut; unsigned char pad[6]; unsigned char w, h; unsigned char pad2[2]; signed char dx, dy; unsigned char pad3[2]; } T;
extern SPRT *NEXT_PRIM;
extern int CURRENT_OT;
extern void SetSprt(SPRT *);
extern void SetSemiTrans(SPRT *, int);
extern void AddPrim(void *, SPRT *);

/* Draws every part of a frame of a frame table at a screen position. */
void drawSpriteFrameParts(A *a, short x, short y, unsigned short idx)
{
    short *e;
    int n;
    unsigned char *s;
    T *t;
    SPRT *p;
    e = (short *)(a->data + idx * 4);
    s = (unsigned char *)(*(char * volatile *)&a->data + e[1]);
    t = (T *)(s + 2);
    n = *e;
    do {
        p = NEXT_PRIM;
        SetSprt(p);
        p->code |= 1;
        SetSemiTrans(p, 0);
        p->x0 = x + t->dx;
        p->y0 = y + t->dy;
        p->u0 = *s;
        n--;
        p->v0 = ((unsigned char *)t)[-1];
        p->w = t->w;
        s += 0x10;
        p->h = t->h;
        p->clut = t->clut;
        AddPrim((void *)(CURRENT_OT + 4), p);
        NEXT_PRIM = NEXT_PRIM + 1;
        t++;
    } while (n != 0);
}
