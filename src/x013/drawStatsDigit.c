// FUNC 80118028 208 X013
// MATCHING 80118028 208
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
extern UV GAME_STATS_DIGIT_UVS[];

/* Draws a digit of the ending statistics. */
void drawStatsDigit(int i, short x, short y)
{
    SPRT *p;

    p = NEXT_PRIM;
    setlen(p, 4);
    setcode(p, 0x65);
    p->r0 = 0x80;
    p->g0 = 0x80;
    p->b0 = 0x80;
    p->x0 = x;
    p->y0 = y;
    p->code &= ~2;
    p->u0 = GAME_STATS_DIGIT_UVS[i].u;
    p->v0 = GAME_STATS_DIGIT_UVS[i].v;
    p->w = 8;
    p->h = 0x10;
    p->clut = 0x7812;
    addPrim((*(u_long*)&SPAD.i1e0) + 0x14, p);
    NEXT_PRIM = (SPRT *)((char *)NEXT_PRIM + 0x14);
}
