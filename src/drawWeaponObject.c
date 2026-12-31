// FUNC 80051088 4360 MAIN0
// MATCHING 80051088 4360
// VERSION SLPS_01144 slps01144 800446C8 4284
#if defined(VERSION_SLPS_01144)
#include "spad.h"
#include "plx.h"
#include "player.h"
#include "TOBJ.H"
#include "gamestate.h"

typedef struct {
    unsigned long tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short x1, y1;
    unsigned char u1, v1;
    unsigned short tpage;
    short x2, y2;
    unsigned char u2, v2;
    unsigned short pad1;
    short x3, y3;
    unsigned char u3, v3;
    unsigned short pad2;
} FT4;

typedef struct {
    short x, y;
    unsigned short w4, w6, w8, w10;
    signed char b12;
    unsigned char b13;
    short w14;
    unsigned short q1[8];
    unsigned short q2[8];
    short w48, w50;
} SH;

typedef struct { short x, y; } P;
typedef struct { char pad[7]; signed char b7; char pad8[0x18 - 8]; unsigned short w18, w1a; } PL;
typedef struct { char pad[0x4c]; unsigned short w4c; } C4C;

extern FT4 *NEXT_PRIM;
extern char *CURRENT_OT;
extern C4C *TASK_C;
extern long LZ_FILE_CTRL;
extern long D_1F800074;
extern unsigned short TICK_COUNT;
extern char VIEW_CAMERA[];
extern SH *WEAPON_STATE;
extern PL *PLAYER_EXT;
extern short D_800801E8, D_800801EA, D_800801EC, D_800801EE;
extern short COS_TABLE[];
extern short NEG_SIN_TABLE[];
extern void SetRotMatrix(void *);
extern void SetTransMatrix(void *);
extern void SetSemiTrans(void *, int);
extern void weaponBuildChainBoxes(TObj *, int, int);
extern int MulCos(int, short);
extern int MulCosDup(int, short);
extern int MulNegSin(int, short);
extern int MulNegSinScaled(int, short);
extern int angleBetweenPoints(P, P);

#define gte_ldv0(r0) __asm__ volatile ("lwc2 $0, 0( %0 );lwc2 $1, 4( %0 )" : : "r"(r0))
#define gte_rtps() __asm__ volatile ("nop;nop;.word 0x4a180001")
#define gte_stflg(r0) __asm__ volatile ("cfc2 $12, $31;nop;sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define gte_stsxy(r0) __asm__ volatile ("swc2 $14, 0( %0 )" : : "r"(r0) : "memory")
#define gte_stszotz(r0) __asm__ volatile ("mfc2 $12, $19;nop;sra $12, $12, 2;sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")

/* Projects a point of the scene to the screen. */
static __inline__ void proj(void)
{
    gte_ldv0(((short*)&SPAD.s60));
    gte_rtps();
    gte_stsxy(&LZ_FILE_CTRL);
    gte_stszotz(&D_1F800074);
}

/* Links a primitive into the drawing list at a given depth. Returns 1 when it is outside the list. */
static __inline__ int otadd(unsigned long *a, char *b, int c, short d, unsigned long e)
{
    int k = c * 4;
    k += d * 4;
    if (k < 0) k = 0;
    k += (int)b;
    if ((unsigned)(k - (int)CURRENT_OT) >= 0xca0) return 1;
    {
        unsigned long v = *(unsigned long *)k;
        *(unsigned long *)k = (unsigned long)a;
        *a = v | e;
    }
    return 0;
}

#define COS(i) COS_TABLE[i]
#define SIN(i) NEG_SIN_TABLE[i]

#define SHADOW(q) { \
    p = NEXT_PRIM; \
    weaponBuildChainBoxes(o, WEAPON_STATE->x, WEAPON_STATE->y); \
    p->code = 0x2c; \
    SetSemiTrans(p, 1); \
    p->tpage = WEAPON_STATE->w8; \
    p->clut = WEAPON_STATE->w10; \
    p->u0 = 0xc0; \
    p->u2 = 0xc0; \
    p->v0 = 0; \
    p->u1 = 0xcf; \
    p->v1 = 0; \
    p->v2 = 0xf; \
    p->u3 = 0xcf; \
    p->v3 = 0xf; \
    p->x0 = q[0]; \
    p->x1 = q[2]; \
    p->x2 = q[4]; \
    p->x3 = q[6]; \
    p->y0 = q[1]; \
    p->y1 = q[3]; \
    p->y2 = q[5]; \
    p->y3 = q[7]; \
    p->r0 = 0x40; \
    p->g0 = 0x40; \
    p->b0 = 0x40; \
    if (otadd((unsigned long *)p, CURRENT_OT + 0x10, D_1F800074, (signed char)o->b0f - 5, 0x9000000) == 0) \
        NEXT_PRIM = NEXT_PRIM + 1; \
}

/* Works out the corners of the weapon's sprite on one side. */
static __inline__ void quadA(FT4 *p, short x, short y, short a0, short a1)
{
int m, n2, m2, n;
    D_800801EC = -(D_800801EC + D_800801E8);
    m = -D_800801EC;
    n = -D_800801EE;
    p->x1 = x + ((m * COS(a1)) >> 12) + ((n * COS((a1 + 0xc0) & 0xff)) >> 12);
    p->y1 = y + ((m * SIN(a1)) >> 12) + ((n * SIN((a1 + 0xc0) & 0xff)) >> 12);
    m2 = D_800801EC + D_800801E8;
    p->x0 = x + ((m2 * COS(a0)) >> 12) + ((n * COS((a0 + 0x40) & 0xff)) >> 12);
    p->y0 = y + ((m2 * SIN(a0)) >> 12) + ((n * SIN((a0 + 0x40) & 0xff)) >> 12);
    n2 = D_800801EE + D_800801EA;
    p->x3 = x + ((m * COS(a1)) >> 12) + ((n2 * COS((a1 + 0x40) & 0xff)) >> 12);
    p->y3 = y + ((m * SIN(a1)) >> 12) + ((n2 * SIN((a1 + 0x40) & 0xff)) >> 12);
    p->x2 = x + ((m2 * COS(a0)) >> 12) + ((n2 * COS((a0 + 0xc0) & 0xff)) >> 12);
    p->y2 = y + ((m2 * SIN(a0)) >> 12) + ((n2 * SIN((a0 + 0xc0) & 0xff)) >> 12);
}

/* Works out the corners of the weapon's sprite on the other side. */
static __inline__ void quadB(FT4 *p, short x, short y, short a0, short a1)
{
int m, n2, m2, n;
    m = -D_800801EC;
    n = -D_800801EE;
    p->x0 = x + ((m * COS(a1)) >> 12) + ((n * COS((a1 + 0xc0) & 0xff)) >> 12);
    p->y0 = y + ((m * SIN(a1)) >> 12) + ((n * SIN((a1 + 0xc0) & 0xff)) >> 12);
    m2 = D_800801EC + D_800801E8;
    p->x1 = x + ((m2 * COS(a0)) >> 12) + ((n * COS((a0 + 0x40) & 0xff)) >> 12);
    p->y1 = y + ((m2 * SIN(a0)) >> 12) + ((n * SIN((a0 + 0x40) & 0xff)) >> 12);
    n2 = D_800801EE + D_800801EA;
    p->x2 = x + ((m * COS(a1)) >> 12) + ((n2 * COS((a1 + 0x40) & 0xff)) >> 12);
    p->y2 = y + ((m * SIN(a1)) >> 12) + ((n2 * SIN((a1 + 0x40) & 0xff)) >> 12);
    p->x3 = x + ((m2 * COS(a0)) >> 12) + ((n2 * COS((a0 + 0xc0) & 0xff)) >> 12);
    p->y3 = y + ((m2 * SIN(a0)) >> 12) + ((n2 * SIN((a0 + 0xc0) & 0xff)) >> 12);
}

/* Draws the player's flying weapon and the quads of its chain. */
void func_800446C8(TObj *o)
{
    P s;
    P t;
    unsigned char tbl[36] = {
        0x00, 0x00, 0x06, 0x16, 0x54, 0x18, 0x00, 0x00, 0x1f, 0x18, 0x60, 0x18,
        0x00, 0x00, 0x40, 0x1d, 0x6f, 0x17, 0x00, 0x00, 0x08, 0x16, 0x58, 0x18,
        0x00, 0x00, 0x24, 0x1a, 0x68, 0x1a, 0x00, 0x00, 0x3c, 0x1a, 0x70, 0x16 };
    short idx;
    short x, y;
    unsigned int a0, a1;
    FT4 *p;
    int ang, c, sn, r;
    short k;
    short t1;

    ((short*)&SPAD.s60)[0] = o->a.p.whole;
    SPAD.s62 = o->y.p.whole;
    if ((*(int*)&GAME.selectedArea) == 0x10005)
        SPAD.s64 = o->b.p.whole >> 2;
    else
        SPAD.s64 = o->b.p.whole;
    SetRotMatrix(((char*)&SPAD.bc0));
    SetTransMatrix(VIEW_CAMERA);
    proj();
    idx = 0;
    x = LZ_FILE_CTRL;
    y = (unsigned long)LZ_FILE_CTRL >> 16;
    WEAPON_STATE->x = x;
    WEAPON_STATE->y = y;
    a0 = o->d8c & 0xff;
    a1 = (o->d8c + 0x80) & 0xff;
    if (PLAYER.obj.b9d)
        k = PLAYER_EXT->b7;
    else
        k = (*(short*)&PLAYER.obj.animFrame);
    switch (k) {
    case 0: case 1: case 2: case 3:
        switch (*(*(unsigned short **)&PLAYER.obj.anim)) {
        case 0xb4: break;
        case 0xbd: idx += 2; break;
        case 0xc0: idx += 4; break;
        case 0xcc: case 0xcd: case 0xce: idx += 0x12; break;
        case 0xd5: idx += 0x14; break;
        case 0xd8: idx += 0x16; break;
        }
        break;
    case 4: case 5:
        switch (*(*(unsigned short **)&PLAYER.obj.anim)) {
        case 0xb7: case 0xb8: case 0xb9: idx += 6; break;
        case 0xbe: idx += 8; break;
        case 0xc1: idx += 10; break;
        case 0xcf: case 0xd0: case 0xd1: idx += 0x18; break;
        case 0xd6: idx += 0x1a; break;
        case 0xd9: idx += 0x1c; break;
        }
        break;
    case 6: case 7:
        switch (*(*(unsigned short **)&PLAYER.obj.anim)) {
        case 0xba: case 0xbb: case 0xbc: idx += 0xc; break;
        case 0xbf: idx += 0xe; break;
        case 0xc2: idx += 0x10; break;
        case 0xd2: case 0xd3: case 0xd4: idx += 0x1e; break;
        case 0xd7: idx += 0x20; break;
        case 0xda: idx += 0x22; break;
        }
        break;
    }
    if (WEAPON_STATE->b12) {
        if (WEAPON_STATE->w48 > 0)
            SHADOW(WEAPON_STATE->q1);
        if (WEAPON_STATE->w50 > 0)
            SHADOW(WEAPON_STATE->q2);
        p = NEXT_PRIM;
        p->code = 0x2d;
        SetSemiTrans(p, 0);
        p->tpage = WEAPON_STATE->w4;
        p->clut = WEAPON_STATE->w10;
        p->u0 = WEAPON_STATE->b13 * 32 - 0x80;
        p->v0 = 0x10;
        p->u1 = WEAPON_STATE->b13 * 32 - 0x61;
        p->v1 = 0x10;
        p->u2 = WEAPON_STATE->b13 * 32 - 0x80;
        p->v2 = 0x1f;
        p->u3 = WEAPON_STATE->b13 * 32 - 0x61;
        p->v3 = 0x1f;
        s.x = WEAPON_STATE->x;
        s.y = WEAPON_STATE->y;
        if (PLX.b6100 && *(*(unsigned short **)&PLAYER.obj.anim) >= 0xdb) {
            c = MulCosDup((PLAYER.obj.d8c + 0x40) & 0xff, 0x18);
            sn = MulNegSin((PLAYER.obj.d8c + 0x40) & 0xff, 0x18);
        } else {
            short t0;
            short kk;
            short an;
            t0 = (signed char)tbl[idx];
            k = (signed char)tbl[idx + 1];
            if (o->animFrame & 1) {
                if (PLAYER.obj.wb0 <= 0) {
                    kk = k;
                    an = PLAYER.obj.d8c + 0x180;
                    an -= t0;
                    c = MulCosDup(an & 0xff, kk);
                    sn = MulNegSin(an & 0xff, kk);
                } else {
                    kk = k;
                    an = PLAYER.obj.d8c + 0x180;
                    an -= t0;
                    c = MulCosDup(an & 0xff, kk);
                    sn = MulNegSin(an & 0xff, kk);
                }
            } else {
                kk = k;
                an = t0 + PLAYER.obj.d8c;
                c = MulCosDup(an & 0xff, kk);
                sn = MulNegSin(an & 0xff, kk);
            }
        }
        t.x = PLAYER_EXT->w18 + c;
        t.y = PLAYER_EXT->w1a + sn;
        r = angleBetweenPoints(t, s);
        {
            int b1 = (r + 0x140) & 0xff;
            int b2;
            p->x0 = t.x + MulCos(b1, 8);
            p->y0 = t.y + MulNegSinScaled(b1, 8);
            b2 = (r + 0xc0) & 0xff;
            p->x2 = t.x + MulCos(b2, 8);
            p->y2 = t.y + MulNegSinScaled(b2, 8);
            p->x1 = s.x + MulCos(b1, 8);
            p->y1 = s.y + MulNegSinScaled(b1, 8);
            p->x3 = s.x + MulCos(b2, 8);
            p->y3 = s.y + MulNegSinScaled(b2, 8);
        }
        if (otadd((unsigned long *)p, CURRENT_OT + 0x10, D_1F800074, (signed char)o->b0f - 3, 0x9000000) == 0)
            NEXT_PRIM = NEXT_PRIM + 1;
    }
    p = NEXT_PRIM;
    p->code = 0x2d;
    SetSemiTrans(p, o->b0d >> 7);
    {
    unsigned short cl;
    p->tpage = WEAPON_STATE->w4;
    cl = WEAPON_STATE->w6;
    k = (TICK_COUNT & 3) * D_800801E8;
    p->u0 = k - 0x80;
    p->v0 = 0;
    p->u1 = p->u0 + (unsigned char)D_800801E8 - 1;
    p->v1 = p->v0;
    p->u2 = p->u0;
    p->v2 = p->v0 + (unsigned char)D_800801EA - 1;
    p->u3 = p->u1;
    p->v3 = p->v2;
    *(unsigned short *)((char *)p + 14) = cl;
    }
    if (PLX.b6100 && *(*(unsigned short **)&PLAYER.obj.anim) >= 0xdb) {
        int t, g = PLAYER.obj.d8c;
        if (o->animFrame & 1)
            t = g + 0xc0;
        else
            t = g + 0x40;
        a0 = t & 0xff;
        a1 = (a0 + 0x80) & 0xff;
    }
    if (o->animFrame & 1)
        quadA(p, x, y, a0, a1);
    else
        quadB(p, x, y, a0, a1);
    if (otadd((unsigned long *)p, CURRENT_OT + 0x10, D_1F800074, (signed char)o->b0f - 4, 0x9000000) == 0)
        NEXT_PRIM = NEXT_PRIM + 1;
}
#else
#include "spad.h"
#include "plx.h"
#include "player.h"
#include "TOBJ.H"
#include "gamestate.h"

typedef struct {
    unsigned long tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short x1, y1;
    unsigned char u1, v1;
    unsigned short tpage;
    short x2, y2;
    unsigned char u2, v2;
    unsigned short pad1;
    short x3, y3;
    unsigned char u3, v3;
    unsigned short pad2;
} FT4;

typedef struct {
    short x, y;
    unsigned short w4, w6, w8, w10;
    signed char b12;
    unsigned char b13;
    short w14;
    unsigned short q1[8];
    unsigned short q2[8];
    short w48, w50;
} SH;

typedef struct { short x, y; } P;
typedef struct { char pad[7]; signed char b7; char pad8[0x18 - 8]; unsigned short w18, w1a; } PL;
typedef struct { char pad[0x4c]; unsigned short w4c; } C4C;

extern FT4 *NEXT_PRIM;
extern char *CURRENT_OT;
extern C4C *TASK_C;
extern long LZ_FILE_CTRL;
extern long D_1F800074;
extern unsigned short TICK_COUNT;
extern char VIEW_CAMERA[];
extern SH *WEAPON_STATE;
extern PL *PLAYER_EXT;
extern short D_800801E8, D_800801EA, D_800801EC, D_800801EE;
extern short COS_TABLE[];
extern short NEG_SIN_TABLE[];
extern void SetRotMatrix(void *);
extern void SetTransMatrix(void *);
extern void SetSemiTrans(void *, int);
extern void weaponBuildChainBoxes(TObj *, int, int);
extern int MulCos(int, short);
extern int MulCosDup(int, short);
extern int MulNegSin(int, short);
extern int MulNegSinScaled(int, short);
extern int angleBetweenPoints(P, P);

#define gte_ldv0(r0) __asm__ volatile ("lwc2 $0, 0( %0 );lwc2 $1, 4( %0 )" : : "r"(r0))
#define gte_rtps() __asm__ volatile ("nop;nop;.word 0x4a180001")
#define gte_stflg(r0) __asm__ volatile ("cfc2 $12, $31;nop;sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define gte_stsxy(r0) __asm__ volatile ("swc2 $14, 0( %0 )" : : "r"(r0) : "memory")
#define gte_stszotz(r0) __asm__ volatile ("mfc2 $12, $19;nop;sra $12, $12, 2;sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")

/* Projects a point of the scene to the screen. */
static __inline__ int proj(void)
{
    gte_ldv0(((short*)&SPAD.s60));
    gte_rtps();
    gte_stflg(&SPAD.i8c);
    if (SPAD.i8c < 0) return 1;
    gte_stsxy(&LZ_FILE_CTRL);
    gte_stszotz(&D_1F800074);
    return 0;
}

/* Links a primitive into the drawing list at a given depth. Returns 1 when it is outside the list. */
static __inline__ int otadd(unsigned long *a, char *b, int c, short d, unsigned long e)
{
    int k = c * 4;
    k += d * 4;
    if (k < 0) k = 0;
    k += (int)b;
    if ((unsigned)(k - (int)CURRENT_OT) >= 0xca0) return 1;
    {
        unsigned long v = *(unsigned long *)k;
        *(unsigned long *)k = (unsigned long)a;
        *a = v | e;
    }
    return 0;
}

#define COS(i) COS_TABLE[i]
#define SIN(i) NEG_SIN_TABLE[i]

#define SHADOW(q) { \
    p = NEXT_PRIM; \
    weaponBuildChainBoxes(o, WEAPON_STATE->x, WEAPON_STATE->y); \
    p->code = 0x2c; \
    SetSemiTrans(p, 1); \
    p->tpage = WEAPON_STATE->w8; \
    p->clut = WEAPON_STATE->w10; \
    p->u0 = 0xc0; \
    p->u2 = 0xc0; \
    p->v0 = 0; \
    p->u1 = 0xcf; \
    p->v1 = 0; \
    p->v2 = 0xf; \
    p->u3 = 0xcf; \
    p->v3 = 0xf; \
    p->x0 = q[0]; \
    p->x1 = q[2]; \
    p->x2 = q[4]; \
    p->x3 = q[6]; \
    p->y0 = q[1]; \
    p->y1 = q[3]; \
    p->y2 = q[5]; \
    p->y3 = q[7]; \
    p->r0 = 0x40; \
    p->g0 = 0x40; \
    p->b0 = 0x40; \
    if (otadd((unsigned long *)p, CURRENT_OT + 0x10, D_1F800074, (signed char)o->b0f - 5, 0x9000000) == 0) \
        NEXT_PRIM = NEXT_PRIM + 1; \
}

/* Works out the corners of the weapon's sprite on one side. */
static __inline__ void quadA(FT4 *p, short x, short y, short a0, short a1)
{
int m, n2, m2, n;
    D_800801EC = -(D_800801EC + D_800801E8);
    m = -D_800801EC;
    n = -D_800801EE;
    p->x1 = x + ((m * COS(a1)) >> 12) + ((n * COS((a1 + 0xc0) & 0xff)) >> 12);
    p->y1 = y + ((m * SIN(a1)) >> 12) + ((n * SIN((a1 + 0xc0) & 0xff)) >> 12);
    m2 = D_800801EC + D_800801E8;
    p->x0 = x + ((m2 * COS(a0)) >> 12) + ((n * COS((a0 + 0x40) & 0xff)) >> 12);
    p->y0 = y + ((m2 * SIN(a0)) >> 12) + ((n * SIN((a0 + 0x40) & 0xff)) >> 12);
    n2 = D_800801EE + D_800801EA;
    p->x3 = x + ((m * COS(a1)) >> 12) + ((n2 * COS((a1 + 0x40) & 0xff)) >> 12);
    p->y3 = y + ((m * SIN(a1)) >> 12) + ((n2 * SIN((a1 + 0x40) & 0xff)) >> 12);
    p->x2 = x + ((m2 * COS(a0)) >> 12) + ((n2 * COS((a0 + 0xc0) & 0xff)) >> 12);
    p->y2 = y + ((m2 * SIN(a0)) >> 12) + ((n2 * SIN((a0 + 0xc0) & 0xff)) >> 12);
}

/* Works out the corners of the weapon's sprite on the other side. */
static __inline__ void quadB(FT4 *p, short x, short y, short a0, short a1)
{
int m, n2, m2, n;
    m = -D_800801EC;
    n = -D_800801EE;
    p->x0 = x + ((m * COS(a1)) >> 12) + ((n * COS((a1 + 0xc0) & 0xff)) >> 12);
    p->y0 = y + ((m * SIN(a1)) >> 12) + ((n * SIN((a1 + 0xc0) & 0xff)) >> 12);
    m2 = D_800801EC + D_800801E8;
    p->x1 = x + ((m2 * COS(a0)) >> 12) + ((n * COS((a0 + 0x40) & 0xff)) >> 12);
    p->y1 = y + ((m2 * SIN(a0)) >> 12) + ((n * SIN((a0 + 0x40) & 0xff)) >> 12);
    n2 = D_800801EE + D_800801EA;
    p->x2 = x + ((m * COS(a1)) >> 12) + ((n2 * COS((a1 + 0x40) & 0xff)) >> 12);
    p->y2 = y + ((m * SIN(a1)) >> 12) + ((n2 * SIN((a1 + 0x40) & 0xff)) >> 12);
    p->x3 = x + ((m2 * COS(a0)) >> 12) + ((n2 * COS((a0 + 0xc0) & 0xff)) >> 12);
    p->y3 = y + ((m2 * SIN(a0)) >> 12) + ((n2 * SIN((a0 + 0xc0) & 0xff)) >> 12);
}

/* Draws the player's flying weapon and the quads of its chain. */
void drawWeaponObject(TObj *o)
{
    P s;
    P t;
    unsigned char tbl[36] = {
        0x00, 0x00, 0x06, 0x16, 0x54, 0x18, 0x00, 0x00, 0x1f, 0x18, 0x60, 0x18,
        0x00, 0x00, 0x40, 0x1d, 0x6f, 0x17, 0x00, 0x00, 0x08, 0x16, 0x58, 0x18,
        0x00, 0x00, 0x24, 0x1a, 0x68, 0x1a, 0x00, 0x00, 0x3c, 0x1a, 0x70, 0x16 };
    short idx;
    short x, y;
    unsigned int a0, a1;
    FT4 *p;
    int ang, c, sn, r;
    short k;
    short t1;

    ((short*)&SPAD.s60)[0] = o->a.p.whole;
    SPAD.s62 = o->y.p.whole;
    if ((*(int*)&GAME.selectedArea) == 0x10005 && TASK_C->w4c != 3)
        SPAD.s64 = o->b.p.whole >> 2;
    else
        SPAD.s64 = o->b.p.whole;
    SetRotMatrix(((char*)&SPAD.bc0));
    SetTransMatrix(VIEW_CAMERA);
    if (proj()) return;
    idx = 0;
    x = LZ_FILE_CTRL;
    y = (unsigned long)LZ_FILE_CTRL >> 16;
    WEAPON_STATE->x = x;
    WEAPON_STATE->y = y;
    a0 = o->d8c & 0xff;
    a1 = (o->d8c + 0x80) & 0xff;
    if (PLAYER.obj.b9d)
        k = PLAYER_EXT->b7;
    else
        k = (*(short*)&PLAYER.obj.animFrame);
    switch (k) {
    case 0: case 1: case 2: case 3:
        switch (*(*(unsigned short **)&PLAYER.obj.anim)) {
        case 0x8b: break;
        case 0x94: idx += 2; break;
        case 0x97: idx += 4; break;
        case 0x9a: case 0x9b: case 0x9c: idx += 0x12; break;
        case 0xa3: idx += 0x14; break;
        case 0xa6: idx += 0x16; break;
        }
        break;
    case 4: case 5:
        switch (*(*(unsigned short **)&PLAYER.obj.anim)) {
        case 0x8e: case 0x8f: case 0x90: idx += 6; break;
        case 0x95: idx += 8; break;
        case 0x98: idx += 10; break;
        case 0x9d: case 0x9e: case 0x9f: idx += 0x18; break;
        case 0xa4: idx += 0x1a; break;
        case 0xa7: idx += 0x1c; break;
        }
        break;
    case 6: case 7:
        switch (*(*(unsigned short **)&PLAYER.obj.anim)) {
        case 0x91: case 0x92: case 0x93: idx += 0xc; break;
        case 0x96: idx += 0xe; break;
        case 0x99: idx += 0x10; break;
        case 0xa0: case 0xa1: case 0xa2: idx += 0x1e; break;
        case 0xa5: idx += 0x20; break;
        case 0xa8: idx += 0x22; break;
        }
        break;
    }
    if (WEAPON_STATE->b12) {
        if (WEAPON_STATE->w48 > 0)
            SHADOW(WEAPON_STATE->q1);
        if (WEAPON_STATE->w50 > 0)
            SHADOW(WEAPON_STATE->q2);
        p = NEXT_PRIM;
        p->code = 0x2d;
        SetSemiTrans(p, 0);
        p->tpage = WEAPON_STATE->w4;
        p->clut = WEAPON_STATE->w10;
        p->u0 = WEAPON_STATE->b13 * 32 - 0x80;
        p->v0 = 0x10;
        p->u1 = WEAPON_STATE->b13 * 32 - 0x61;
        p->v1 = 0x10;
        p->u2 = WEAPON_STATE->b13 * 32 - 0x80;
        p->v2 = 0x1f;
        p->u3 = WEAPON_STATE->b13 * 32 - 0x61;
        p->v3 = 0x1f;
        s.x = WEAPON_STATE->x;
        s.y = WEAPON_STATE->y;
        if (PLX.b6100 && *(*(unsigned short **)&PLAYER.obj.anim) >= 0xa9) {
            c = MulCosDup((PLAYER.obj.d8c + 0x40) & 0xff, 0x18);
            sn = MulNegSin((PLAYER.obj.d8c + 0x40) & 0xff, 0x18);
        } else {
            short t0;
            short kk;
            short an;
            t0 = (signed char)tbl[idx];
            k = (signed char)tbl[idx + 1];
            if (o->animFrame & 1) {
                if (PLAYER.obj.wb0 <= 0) {
                    kk = k;
                    an = PLAYER.obj.d8c + 0x180;
                    an -= t0;
                    c = MulCosDup(an & 0xff, kk);
                    sn = MulNegSin(an & 0xff, kk);
                } else {
                    kk = k;
                    an = PLAYER.obj.d8c + 0x180;
                    an -= t0;
                    c = MulCosDup(an & 0xff, kk);
                    sn = MulNegSin(an & 0xff, kk);
                }
            } else {
                kk = k;
                an = t0 + PLAYER.obj.d8c;
                c = MulCosDup(an & 0xff, kk);
                sn = MulNegSin(an & 0xff, kk);
            }
        }
        t.x = PLAYER_EXT->w18 + c;
        t.y = PLAYER_EXT->w1a + sn;
        r = angleBetweenPoints(t, s);
        {
            int b1 = (r + 0x140) & 0xff;
            int b2;
            p->x0 = t.x + MulCos(b1, 8);
            p->y0 = t.y + MulNegSinScaled(b1, 8);
            b2 = (r + 0xc0) & 0xff;
            p->x2 = t.x + MulCos(b2, 8);
            p->y2 = t.y + MulNegSinScaled(b2, 8);
            p->x1 = s.x + MulCos(b1, 8);
            p->y1 = s.y + MulNegSinScaled(b1, 8);
            p->x3 = s.x + MulCos(b2, 8);
            p->y3 = s.y + MulNegSinScaled(b2, 8);
        }
        if (otadd((unsigned long *)p, CURRENT_OT + 0x10, D_1F800074, (signed char)o->b0f - 3, 0x9000000) == 0)
            NEXT_PRIM = NEXT_PRIM + 1;
    }
    p = NEXT_PRIM;
    p->code = 0x2d;
    SetSemiTrans(p, o->b0d >> 7);
    {
    unsigned short cl;
    p->tpage = WEAPON_STATE->w4;
    cl = WEAPON_STATE->w6;
    k = (TICK_COUNT & 3) * D_800801E8;
    p->u0 = k - 0x80;
    p->v0 = 0;
    p->u1 = p->u0 + (unsigned char)D_800801E8 - 1;
    p->v1 = p->v0;
    p->u2 = p->u0;
    p->v2 = p->v0 + (unsigned char)D_800801EA - 1;
    p->u3 = p->u1;
    p->v3 = p->v2;
    *(unsigned short *)((char *)p + 14) = cl;
    }
    if (PLX.b6100 && *(*(unsigned short **)&PLAYER.obj.anim) >= 0xa9) {
        int t, g = PLAYER.obj.d8c;
        if (o->animFrame & 1)
            t = g + 0xc0;
        else
            t = g + 0x40;
        a0 = t & 0xff;
        a1 = (a0 + 0x80) & 0xff;
    }
    if (o->animFrame & 1)
        quadA(p, x, y, a0, a1);
    else
        quadB(p, x, y, a0, a1);
    if (otadd((unsigned long *)p, CURRENT_OT + 0x10, D_1F800074, (signed char)o->b0f - 4, 0x9000000) == 0)
        NEXT_PRIM = NEXT_PRIM + 1;
}
#endif
