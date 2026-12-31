// FUNC 80056e4c 860 MAIN0
// MATCHING 80056e4c 860
// VERSION SLPS_01144 slps01144 8004A2DC 776
#if defined(VERSION_SLPS_01144)
// VERSION SLPS_01144 slps01144 8004A2DC 776
#if defined(VERSION_SLPS_01144)
#include "anim.h"
#include "spad.h"
/* Matched (n54). Key points: `s` and `hh` must be single-set pseudos (one expression each) so that
   sched1 boosts `addu s0` ("birthing" insn) and places the a0 copy between sb6 and the call; the
   two dead (use (reg)) insns combine leaves for the /100 sign-fixups then land in the lhu->sb stalls
   and keep `move a0,s2` out of them in sched2. Second o->d3c read is volatile (sibling style) to
   keep both loads; it is not the first insn so reorg can still steal li a1,1 for the bnez slot. */
#include "TOBJ.H"
#include "gamestate.h"
#include "gametask.h"
typedef struct {
    unsigned long tag;
    unsigned char r0, g0, b0, code;
    unsigned short x0, y0;
    unsigned char u0, v0; unsigned short clut;
    unsigned short x1, y1;
    unsigned char u1, v1; unsigned short tpage;
    unsigned short x2, y2;
    unsigned char u2, v2; unsigned short pad2;
    unsigned short x3, y3;
    unsigned char u3, v3; unsigned short pad3;
} PolyFT4;
typedef struct { short vx, vy, vz, pad; } SVec;
extern SVec WORK_VEC_A;
extern long LZ_FILE_CTRL;
extern char VIEW_CAMERA[];
extern PolyFT4 *NEXT_PRIM;
extern int CURRENT_OT;
extern void SetRotMatrix(void *);
extern void SetTransMatrix(void *);
extern void SetSemiTrans(PolyFT4 *, int);
#define gte_ldv0(r0) __asm__ volatile ("lwc2 $0, 0( %0 );lwc2 $1, 4( %0 )" : : "r"(r0))
#define gte_rtps() __asm__ volatile ("nop;nop;.word 0x4a180001")
#define gte_stflg(r0) __asm__ volatile ("cfc2 $12, $31;nop;sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define gte_stsxy(r0) __asm__ volatile ("swc2 $14, 0( %0 )" : : "r"(r0) : "memory")
#define gte_stszotz(r0) __asm__ volatile ("mfc2 $12, $19;nop;sra $12, $12, 2;sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
/* Projects a point of the scene to the screen. */
static __inline__ int project(void)
{
    gte_ldv0(&WORK_VEC_A);
    gte_rtps();
    gte_stsxy(&LZ_FILE_CTRL);
    gte_stszotz(&SPAD.i74);
    return 0;
    gte_stflg(&SPAD.i8c);
    if (SPAD.i8c < 0) return 1;
}

/* Links a primitive into the drawing list at a given depth. Returns 1 when it is outside the list. */
static __inline__ int addprim(unsigned *a, char *b, int c, int d, unsigned e)
{
    d = ((signed char)d + c) << 2;
    if (d < 0) d = 0;
    d += (int)b;
    if ((unsigned)(d - CURRENT_OT) >= 0xca0) return 1;
    {
        unsigned v = *(unsigned *)d;
        *(unsigned *)d = (unsigned)a;
        *a = v | e;
    }
    return 0;
}

/* Draws a single sprite scaled by a percentage and tinted grey. */
void func_8004A2DC(TObj *o)
{
    PolyFT4 *p;
    SprFrag *s;
    int xy;
    int t;
    int z;
    unsigned short *a;
    short *hh;
    unsigned char w, h;
    short u;
    unsigned char v;

    WORK_VEC_A.vx = o->a.p.whole;
    WORK_VEC_A.vy = o->y.p.whole;
    if ((*(int*)&GAME.selectedArea) == 0x10005)
        WORK_VEC_A.vz = o->b.p.whole >> 2;
    else
        WORK_VEC_A.vz = o->b.p.whole;
    SetRotMatrix(((char*)&SPAD.bc0));
    SetTransMatrix(VIEW_CAMERA);
    if (project()) return;
    a = (unsigned short *)o->anim;
    hh = (short *)(o->d3c + *a * 4);
    xy = LZ_FILE_CTRL;
    s = (SprFrag *)(*(volatile int *)&o->d3c + hh[1]);
    p = NEXT_PRIM;
    p->code = 0x2c;
    p->r0 = o->wb4;
    p->g0 = o->wb4;
    p->b0 = o->wb4;
    SetSemiTrans(p, 1);
    p->tpage = o->w1e;
    u = s->u; v = s->v; w = s->w; h = s->h;
    p->u0 = u; p->v0 = v; p->v1 = v; p->u1 = w + u;
    p->u2 = u; p->v2 = v + h; p->u3 = w + u; p->v3 = v + h;
    p->x0 = xy + (s->dx * (unsigned short)o->wb8) / 200;
    p->y0 = (xy >> 16) + (s->dy * (unsigned short)o->wb8) / 200;
    t = (w * (unsigned short)o->wb8) / 100;
    p->y1 = *(volatile unsigned short *)&p->y0;
    p->x2 = p->x0;
    p->x1 = p->x0 + t - 1;
    p->y2 = p->y0 + (h * (unsigned short)o->wb8) / 100 - 1;
    p->x3 = p->x1;
    p->y3 = p->y2;
    z = SPAD.i74;
    p->clut = o->w08;
    if (addprim((unsigned *)p, (char *)(CURRENT_OT + 0x10), z, o->b0f, 0x9000000) == 0)
        NEXT_PRIM = (PolyFT4 *)((char *)NEXT_PRIM + 0x28);
}
#endif
#else
#include "anim.h"
#include "spad.h"
/* Matched (n54). Key points: `s` and `hh` must be single-set pseudos (one expression each) so that
   sched1 boosts `addu s0` ("birthing" insn) and places the a0 copy between sb6 and the call; the
   two dead (use (reg)) insns combine leaves for the /100 sign-fixups then land in the lhu->sb stalls
   and keep `move a0,s2` out of them in sched2. Second o->d3c read is volatile (sibling style) to
   keep both loads; it is not the first insn so reorg can still steal li a1,1 for the bnez slot. */
#include "TOBJ.H"
#include "gamestate.h"
#include "gametask.h"
typedef struct {
    unsigned long tag;
    unsigned char r0, g0, b0, code;
    unsigned short x0, y0;
    unsigned char u0, v0; unsigned short clut;
    unsigned short x1, y1;
    unsigned char u1, v1; unsigned short tpage;
    unsigned short x2, y2;
    unsigned char u2, v2; unsigned short pad2;
    unsigned short x3, y3;
    unsigned char u3, v3; unsigned short pad3;
} PolyFT4;
typedef struct { short vx, vy, vz, pad; } SVec;
extern SVec WORK_VEC_A;
extern long LZ_FILE_CTRL;
extern char VIEW_CAMERA[];
extern PolyFT4 *NEXT_PRIM;
extern int CURRENT_OT;
extern void SetRotMatrix(void *);
extern void SetTransMatrix(void *);
extern void SetSemiTrans(PolyFT4 *, int);
#define gte_ldv0(r0) __asm__ volatile ("lwc2 $0, 0( %0 );lwc2 $1, 4( %0 )" : : "r"(r0))
#define gte_rtps() __asm__ volatile ("nop;nop;.word 0x4a180001")
#define gte_stflg(r0) __asm__ volatile ("cfc2 $12, $31;nop;sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define gte_stsxy(r0) __asm__ volatile ("swc2 $14, 0( %0 )" : : "r"(r0) : "memory")
#define gte_stszotz(r0) __asm__ volatile ("mfc2 $12, $19;nop;sra $12, $12, 2;sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
/* Projects a point of the scene to the screen. */
static __inline__ int project(void)
{
    gte_ldv0(&WORK_VEC_A);
    gte_rtps();
    gte_stflg(&SPAD.i8c);
    if (SPAD.i8c < 0) return 1;
    gte_stsxy(&LZ_FILE_CTRL);
    gte_stszotz(&SPAD.i74);
    return 0;
}

/* Links a primitive into the drawing list at a given depth. Returns 1 when it is outside the list. */
static __inline__ int addprim(unsigned *a, char *b, int c, int d, unsigned e)
{
    d = ((signed char)d + c) << 2;
    if (d < 0) d = 0;
    d += (int)b;
    if ((unsigned)(d - CURRENT_OT) >= 0xca0) return 1;
    {
        unsigned v = *(unsigned *)d;
        *(unsigned *)d = (unsigned)a;
        *a = v | e;
    }
    return 0;
}

/* Draws a single sprite scaled by a percentage and tinted grey. */
void drawObjectSpriteScaled3D(TObj *o)
{
    PolyFT4 *p;
    SprFrag *s;
    int xy;
    int t;
    int z;
    unsigned short *a;
    short *hh;
    unsigned char w, h;
    short u;
    unsigned char v;

    WORK_VEC_A.vx = o->a.p.whole;
    WORK_VEC_A.vy = o->y.p.whole;
    if ((*(int*)&GAME.selectedArea) == 0x10005 && *(unsigned short *)&TASK_C->mode != 3)
        WORK_VEC_A.vz = o->b.p.whole >> 2;
    else
        WORK_VEC_A.vz = o->b.p.whole;
    SetRotMatrix(((char*)&SPAD.bc0));
    SetTransMatrix(VIEW_CAMERA);
    if (project()) return;
    a = (unsigned short *)o->anim;
    hh = (short *)(o->d3c + *a * 4);
    xy = LZ_FILE_CTRL;
    s = (SprFrag *)(*(volatile int *)&o->d3c + hh[1]);
    p = NEXT_PRIM;
    p->code = 0x2c;
    p->r0 = o->wb4;
    p->g0 = o->wb4;
    p->b0 = o->wb4;
    SetSemiTrans(p, 1);
    p->tpage = o->w1e;
    u = s->u; v = s->v; w = s->w; h = s->h;
    p->u0 = u; p->v0 = v; p->v1 = v; p->u1 = w + u;
    p->u2 = u; p->v2 = v + h; p->u3 = w + u; p->v3 = v + h;
    p->x0 = xy + (s->dx * (unsigned short)o->wb8) / 200;
    p->y0 = (xy >> 16) + (s->dy * (unsigned short)o->wb8) / 200;
    t = (w * (unsigned short)o->wb8) / 100;
    p->y1 = *(volatile unsigned short *)&p->y0;
    p->x2 = p->x0;
    p->x1 = p->x0 + t - 1;
    p->y2 = p->y0 + (h * (unsigned short)o->wb8) / 100 - 1;
    p->x3 = p->x1;
    p->y3 = p->y2;
    z = SPAD.i74;
    p->clut = o->w08;
    if (addprim((unsigned *)p, (char *)(CURRENT_OT + 0x10), z, o->b0f, 0x9000000) == 0)
        NEXT_PRIM = (PolyFT4 *)((char *)NEXT_PRIM + 0x28);
}
#endif
