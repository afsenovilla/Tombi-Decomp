// FUNC 8002df70 988 MAIN0
// MATCHING 8002df70 988
// VERSION SLPM_80165 slpm80165 8002D548 988
#if defined(VERSION_SLPM_80165)
// Demo version of PAL main0 8002DF70 (loadMessageGlyph.c): glyph offset at +0x10 (PAL +0x90).
#include "spad.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u_long;
typedef struct { short x, y; short w, h; } RECT;
typedef struct { u_long tag; u_long code[3]; u_long p[13]; } DR_LOAD;
typedef struct { unsigned addr : 24; unsigned len : 8; u8 r0, g0, b0, code; } P_TAG;
#define setaddr(p, _addr) (((P_TAG *)(p))->addr = (u_long)(_addr))
#define getaddr(p) (u_long)(((P_TAG *)(p))->addr)
#define addPrim(ot, p) setaddr(p, getaddr(ot)), setaddr(ot, p)
#define setRECT(r, _x, _y, _w, _h) (r)->x = (_x), (r)->y = (_y), (r)->w = (_w), (r)->h = (_h)
extern void SetDrawLoad(DR_LOAD *p, RECT *rect);

typedef struct {
    short id;
    u16 mask;
    u8 x, y, b6, b7, b8, b9;
} GlyphSlot;
extern GlyphSlot GLYPH_CACHE[];
extern u16 *WFM3_DATA[];

/* Finds a character in the glyph cache, or loads its picture into a free entry. Returns the entry. */
short loadMessageGlyph(int p, int id, int bank)
{
    RECT rect;
    int i;
    int freeSlot;
    int j;
    short key;
    int n;
    u16 *src;
    u16 *dst;
    u16 w;
    u16 h;
    u16 a;
    u16 b;
    DR_LOAD *load;

    freeSlot = -1;
    key = (bank << 12) | (id & 0xfff);
    for (i = 0; i < 0x3c; i++) {
        if (GLYPH_CACHE[i].id == key) {
            GLYPH_CACHE[i].mask |= 1 << p;
            return i;
        }
        if (GLYPH_CACHE[i].id == -1) {
            freeSlot = i;
        }
    }
    if ((short)freeSlot == -1) {
        return -1;
    }
    GLYPH_CACHE[(short)freeSlot].mask |= 1 << p;
    src = WFM3_DATA[bank];
    dst = (u16 *)(id * 2 + (int)src);
    src = (u16 *)((u8 *)src + dst[0x8]);
    w = *src++;
    h = *src++;
    n = w * h;
    a = *src++;
    b = *src++;
    GLYPH_CACHE[(short)freeSlot].id = key;
    GLYPH_CACHE[(short)freeSlot].b8 = 0;
    GLYPH_CACHE[(short)freeSlot].b6 = a;
    GLYPH_CACHE[(short)freeSlot].b7 = h;
    GLYPH_CACHE[(short)freeSlot].b9 = b;
    if (n < 0x1b) {
        load = (DR_LOAD *)(*(int*)&SPAD.p164);
        setRECT(&rect, GLYPH_CACHE[(short)freeSlot].x, GLYPH_CACHE[(short)freeSlot].y, w, h);
        SetDrawLoad(load, &rect);
        dst = (u16 *)load->p;
        for (j = 0; j < w * h; j++) {
            *dst++ = *src++;
        }
        addPrim((*(u_long*)&SPAD.i1e0) + 4, load);
        (*(int*)&SPAD.p164) += sizeof(DR_LOAD);
    } else {
        load = (DR_LOAD *)(*(int*)&SPAD.p164);
        setRECT(&rect, GLYPH_CACHE[(short)freeSlot].x, GLYPH_CACHE[(short)freeSlot].y, w, h >> 1);
        SetDrawLoad(load, &rect);
        dst = (u16 *)load->p;
        for (j = 0; j < w * (u16)(h >> 1); j++) {
            *dst++ = *src++;
        }
        addPrim((*(u_long*)&SPAD.i1e0) + 4, load);
        (*(int*)&SPAD.p164) += sizeof(DR_LOAD);
        load = (DR_LOAD *)(*(int*)&SPAD.p164);
        setRECT(&rect, GLYPH_CACHE[(short)freeSlot].x, GLYPH_CACHE[(short)freeSlot].y + (h >> 1), w, h >> 1);
        SetDrawLoad(load, &rect);
        dst = (u16 *)load->p;
        for (j = 0; j < w * (u16)(h >> 1); j++) {
            *dst++ = *src++;
        }
        addPrim((*(u_long*)&SPAD.i1e0) + 4, load);
        (*(int*)&SPAD.p164) += sizeof(DR_LOAD);
    }
    return freeSlot;
}
#else
#include "spad.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u_long;
typedef struct { short x, y; short w, h; } RECT;
typedef struct { u_long tag; u_long code[3]; u_long p[13]; } DR_LOAD;
typedef struct { unsigned addr : 24; unsigned len : 8; u8 r0, g0, b0, code; } P_TAG;
#define setaddr(p, _addr) (((P_TAG *)(p))->addr = (u_long)(_addr))
#define getaddr(p) (u_long)(((P_TAG *)(p))->addr)
#define addPrim(ot, p) setaddr(p, getaddr(ot)), setaddr(ot, p)
#define setRECT(r, _x, _y, _w, _h) (r)->x = (_x), (r)->y = (_y), (r)->w = (_w), (r)->h = (_h)
extern void SetDrawLoad(DR_LOAD *p, RECT *rect);

typedef struct {
    short id;
    u16 mask;
    u8 x, y, b6, b7, b8, b9;
} GlyphSlot;
extern GlyphSlot GLYPH_CACHE[];
extern u16 *WFM3_DATA[];

/* Finds a character in the glyph cache, or loads its picture into a free entry. Returns the entry. */
short loadMessageGlyph(int p, int id, int bank)
{
    RECT rect;
    int i;
    int freeSlot;
    int j;
    short key;
    int n;
    u16 *src;
    u16 *dst;
    u16 w;
    u16 h;
    u16 a;
    u16 b;
    DR_LOAD *load;

#ifdef PORT2
    /* the keyboard icons' wide keys (port2/shims/prompts.c port_kb_piece): glyph ids 0xF80.. are pieces of a key drawn
       by the port, written into the dialogue by runtime/kb_text.c */
    extern const u16 *port_kb_piece(int id, int slot, int *adv);
    int port_piece = (id & 0xfff) >= 0xF80;
    if (port_piece && WFM3_DATA[bank] && (id & 0xfff) < WFM3_DATA[bank][7]) port_piece = 0;
    if (!port_piece)
    /* a glyph id past the bank's glyph count (u16 at +0xE; a broken or overwritten WFM, e.g. a patched file whose load
       list entry kept the old size) read a wild glyph image and could crash: drawn as nothing (like a full cache) */
    if (WFM3_DATA[bank] == 0 || (id & 0xfff) >= WFM3_DATA[bank][7]) {
        static int warned;
        if (!warned) {
            extern void port_printf(const char *, ...);
            warned = 1;
            port_printf("[port] loadMessageGlyph: glyph %d of bank %d out of range (%d glyphs): skipped\n",
                    id & 0xfff, bank, WFM3_DATA[bank] ? WFM3_DATA[bank][7] : 0);
        }
        return -1;
    }
#endif
    freeSlot = -1;
    key = (bank << 12) | (id & 0xfff);
    for (i = 0; i < 0x3c; i++) {
        if (GLYPH_CACHE[i].id == key) {
            GLYPH_CACHE[i].mask |= 1 << p;
            return i;
        }
        if (GLYPH_CACHE[i].id == -1) {
            freeSlot = i;
        }
    }
    if ((short)freeSlot == -1) {
        return -1;
    }
#ifdef PORT2
    if (port_piece) {
        int adv = 0;
        src = (u16 *)port_kb_piece(id & 0xfff, (short)freeSlot, &adv);
        if (!src) return -1;   /* (the key changed since the text was written: nothing) */
        w = 3;
        h = 16;
        n = w * h;
        a = adv;
        b = 0;
    } else {
#endif
    GLYPH_CACHE[(short)freeSlot].mask |= 1 << p;
    src = WFM3_DATA[bank];
    dst = (u16 *)(id * 2 + (int)src);
    src = (u16 *)((u8 *)src + dst[0x48]);
    w = *src++;
    h = *src++;
    n = w * h;
    a = *src++;
    b = *src++;
#ifdef PORT2
    {   /* controller-specific button prompts (port2/shims/prompts.c): the PS1 button glyphs drawn for the pad in use */
        extern const u16 *port_prompt_glyph(const u16 *, int, int, int);
        src = (u16 *)port_prompt_glyph(src, w, h, (short)freeSlot);
    }
    }
    if (port_piece) GLYPH_CACHE[(short)freeSlot].mask |= 1 << p;
#endif
    GLYPH_CACHE[(short)freeSlot].id = key;
    GLYPH_CACHE[(short)freeSlot].b8 = 0;
    GLYPH_CACHE[(short)freeSlot].b6 = a;
    GLYPH_CACHE[(short)freeSlot].b7 = h;
    GLYPH_CACHE[(short)freeSlot].b9 = b;
    if (n < 0x1b) {
        load = (DR_LOAD *)(*(int*)&SPAD.p164);
        setRECT(&rect, GLYPH_CACHE[(short)freeSlot].x, GLYPH_CACHE[(short)freeSlot].y, w, h);
        SetDrawLoad(load, &rect);
        dst = (u16 *)load->p;
        for (j = 0; j < w * h; j++) {
            *dst++ = *src++;
        }
        addPrim((*(u_long*)&SPAD.i1e0) + 4, load);
        (*(int*)&SPAD.p164) += sizeof(DR_LOAD);
    } else {
        load = (DR_LOAD *)(*(int*)&SPAD.p164);
        setRECT(&rect, GLYPH_CACHE[(short)freeSlot].x, GLYPH_CACHE[(short)freeSlot].y, w, h >> 1);
        SetDrawLoad(load, &rect);
        dst = (u16 *)load->p;
        for (j = 0; j < w * (u16)(h >> 1); j++) {
            *dst++ = *src++;
        }
        addPrim((*(u_long*)&SPAD.i1e0) + 4, load);
        (*(int*)&SPAD.p164) += sizeof(DR_LOAD);
        load = (DR_LOAD *)(*(int*)&SPAD.p164);
        setRECT(&rect, GLYPH_CACHE[(short)freeSlot].x, GLYPH_CACHE[(short)freeSlot].y + (h >> 1), w, h >> 1);
        SetDrawLoad(load, &rect);
        dst = (u16 *)load->p;
        for (j = 0; j < w * (u16)(h >> 1); j++) {
            *dst++ = *src++;
        }
        addPrim((*(u_long*)&SPAD.i1e0) + 4, load);
        (*(int*)&SPAD.p164) += sizeof(DR_LOAD);
    }
    return freeSlot;
}
#endif
