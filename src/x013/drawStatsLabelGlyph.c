// FUNC 80117b4c 196 X013
// MATCHING 80117b4c 196
#include "spad.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u_long;
typedef struct { unsigned addr : 24; unsigned len : 8; u8 r0, g0, b0, code; } P_TAG;
typedef struct { u_long tag; u8 r0, g0, b0, code; short x0, y0; u8 u0, v0; u16 clut; short w, h; } SPRT;
typedef struct { u16 u, v; } UV;
#define setaddr(p, _addr) (((P_TAG *)(p))->addr = (u_long)(_addr))
#define getaddr(p) (u_long)(((P_TAG *)(p))->addr)
#define addPrim(ot, p) setaddr(p, getaddr(ot)), setaddr(ot, p)
#define setlen(p, _len) (((P_TAG *)(p))->len = (u8)(_len))
#define setcode(p, _code) (((P_TAG *)(p))->code = (u8)(_code))
extern SPRT *NEXT_PRIM;
typedef struct { short x, y; u8 u, v; } SP;

/* Draws a letter of the labels of the ending statistics. */
void drawStatsLabelGlyph(SP *s)
{
    SPRT *p;

    p = NEXT_PRIM;
    setlen(p, 4);
    setcode(p, 0x65);
    p->r0 = 0x80;
    p->g0 = 0x80;
    p->b0 = 0x80;
    p->code &= ~2;
    p->x0 = s->x;
    p->y0 = s->y;
    p->u0 = s->u;
    p->v0 = s->v;
    p->w = 8;
    p->h = 0x10;
    p->clut = 0x7812;
    addPrim((*(u_long*)&SPAD.i1e0) + 0x14, p);
    NEXT_PRIM = (SPRT *)((char *)NEXT_PRIM + 0x14);
}
