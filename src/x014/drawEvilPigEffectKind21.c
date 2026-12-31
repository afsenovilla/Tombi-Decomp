// FUNC 80118ddc 756 X014
// MATCHING 80118ddc 756
// VERSION SCES_01331_R0 x14 8011886C 712
#if defined(VERSION_SCES_01331_R0)
// PAL Rev 0 version of PAL x014 80118ddc (drawEvilPigEffectKind21.c): the Rev 1 C without the GetGraphType() check (the draw mode is always 0x20)
#include "spad.h"
#include "TOBJ.H"
#include "camera.h"
typedef struct { short m[3][3]; int t[3]; } MATRIX;
typedef struct { short vx, vy, vz, pad; } SVECTOR;
extern MATRIX D_1f800000, OBJECT_MATRIX;
extern SVECTOR WORK_VEC_B;
extern long LZ_FILE_CTRL;
extern char *NEXT_PRIM;
extern void getBaseMatrix(MATRIX *);
extern void FUN_8006481c(int, MATRIX *);
extern void FUN_800644dc(int, MATRIX *);
extern void FUN_8006467c(int, MATRIX *);
extern void FUN_8006395c(MATRIX *, MATRIX *, MATRIX *);
extern void FUN_80063bcc(SVECTOR *, int *);
extern void FUN_80063ddc(MATRIX *);
extern void FUN_80063e6c(MATRIX *);
extern int insertPrimWithBias(void *, int, int, int, unsigned);
extern int GetGraphType(void);
extern void SetDrawMode(void *, int, int, int, void *);
extern void AddPrim(void *, void *);

#define gte_ldv3(r0, r1, r2) __asm__ volatile ("lwc2 $0, 0( %0 );lwc2 $1, 4( %0 );lwc2 $2, 0( %1 );lwc2 $3, 4( %1 );lwc2 $4, 0( %2 );lwc2 $5, 4( %2 )" : : "r"(r0), "r"(r1), "r"(r2))
#define gte_rtpt() __asm__ volatile ("nop;nop;.word 0x4a280030")
#define gte_stsxy3_g4(r0) __asm__ volatile ("swc2 $12, 8( %0 );swc2 $13, 16( %0 );swc2 $14, 24( %0 )" : : "r"(r0) : "memory")
#define gte_ldv0(r0) __asm__ volatile ("lwc2 $0, 0( %0 );lwc2 $1, 4( %0 )" : : "r"(r0))
#define gte_rtps() __asm__ volatile ("nop;nop;.word 0x4a180001")
#define gte_avsz4() __asm__ volatile ("nop;nop;.word 0x4b68002e")
#define gte_stotz(r0) __asm__ volatile ("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")
#define gte_stsxy(r0) __asm__ volatile ("swc2 $14, 0( %0 )" : : "r"(r0) : "memory")

/* Draws an effect of the Evil Pigs made of a quad. */
void drawEvilPigEffectKind21(TObj *o)
{
    char *vb4;
    char *vbc;
    char *vc4;
    char *vcc;
    unsigned char *p;
    unsigned char *q;

    getBaseMatrix(&OBJECT_MATRIX);
    FUN_8006481c(o->d8c, &OBJECT_MATRIX);
    FUN_800644dc(o->d84, &OBJECT_MATRIX);
    FUN_8006467c(o->d88, &OBJECT_MATRIX);
    WORK_VEC_B.vx = o->a.p.whole;
    WORK_VEC_B.vy = o->y.p.whole;
    WORK_VEC_B.vz = o->b.p.whole;
    FUN_8006395c(&VIEW_CAMERA.m, &OBJECT_MATRIX, &D_1f800000);
    FUN_80063bcc(&WORK_VEC_B, D_1f800000.t);
    D_1f800000.t[0] += VIEW_CAMERA.m.t[0];
    D_1f800000.t[1] += VIEW_CAMERA.m.t[1];
    D_1f800000.t[2] += VIEW_CAMERA.m.t[2];
    FUN_80063ddc(&D_1f800000);
    FUN_80063e6c(&D_1f800000);
    p = (unsigned char *)NEXT_PRIM;
    p[7] = 0x3b;
    {
        unsigned short c = o->w74;
        p[6] = c;
        p[4] = p[5] = (unsigned char)c / 3;
    }
    {
        unsigned short c = o->w76;
        p[0xe] = c;
        p[0xc] = p[0xd] = (unsigned char)c / 3;
    }
    {
        unsigned short c = o->w78;
        p[0x16] = c;
        p[0x14] = p[0x15] = (unsigned char)c / 3;
    }
    {
        unsigned short c = o->w7a;
        p[0x1e] = c;
        p[0x1c] = p[0x1d] = (unsigned char)c / 3;
    }
    vb4 = (char *)o + 0xb4;
    vbc = (char *)o + 0xbc;
    vcc = (char *)o + 0xcc;
    vc4 = (char *)o + 0xc4;
    gte_ldv3(vb4, vbc, vc4);
    gte_rtpt();
    gte_stsxy3_g4(p);
    gte_ldv0(vcc);
    gte_rtps();
    gte_avsz4();
    gte_stotz(&LZ_FILE_CTRL);
    gte_stsxy(p + 0x20);
    insertPrimWithBias(p, SPAD.i1e0 + 0x10, LZ_FILE_CTRL, (signed char)o->b0f, 0x8000000);
    NEXT_PRIM += 0x24;
    q = (unsigned char *)NEXT_PRIM;
    SetDrawMode(q, 0, 0, 0x20, 0);
    AddPrim((int *)SPAD.i1e0 + (LZ_FILE_CTRL + 4) + (signed char)o->b0f, q);
    NEXT_PRIM += 0xc;
}
#else
#include "spad.h"
#include "TOBJ.H"
#include "camera.h"
typedef struct { short m[3][3]; int t[3]; } MATRIX;
typedef struct { short vx, vy, vz, pad; } SVECTOR;
extern MATRIX D_1f800000, OBJECT_MATRIX;
extern SVECTOR WORK_VEC_B;
extern long LZ_FILE_CTRL;
extern char *NEXT_PRIM;
extern void getBaseMatrix(MATRIX *);
extern void FUN_8006481c(int, MATRIX *);
extern void FUN_800644dc(int, MATRIX *);
extern void FUN_8006467c(int, MATRIX *);
extern void FUN_8006395c(MATRIX *, MATRIX *, MATRIX *);
extern void FUN_80063bcc(SVECTOR *, int *);
extern void FUN_80063ddc(MATRIX *);
extern void FUN_80063e6c(MATRIX *);
extern int insertPrimWithBias(void *, int, int, int, unsigned);
extern int GetGraphType(void);
extern void SetDrawMode(void *, int, int, int, void *);
extern void AddPrim(void *, void *);

#define gte_ldv3(r0, r1, r2) __asm__ volatile ("lwc2 $0, 0( %0 );lwc2 $1, 4( %0 );lwc2 $2, 0( %1 );lwc2 $3, 4( %1 );lwc2 $4, 0( %2 );lwc2 $5, 4( %2 )" : : "r"(r0), "r"(r1), "r"(r2))
#define gte_rtpt() __asm__ volatile ("nop;nop;.word 0x4a280030")
#define gte_stsxy3_g4(r0) __asm__ volatile ("swc2 $12, 8( %0 );swc2 $13, 16( %0 );swc2 $14, 24( %0 )" : : "r"(r0) : "memory")
#define gte_ldv0(r0) __asm__ volatile ("lwc2 $0, 0( %0 );lwc2 $1, 4( %0 )" : : "r"(r0))
#define gte_rtps() __asm__ volatile ("nop;nop;.word 0x4a180001")
#define gte_avsz4() __asm__ volatile ("nop;nop;.word 0x4b68002e")
#define gte_stotz(r0) __asm__ volatile ("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")
#define gte_stsxy(r0) __asm__ volatile ("swc2 $14, 0( %0 )" : : "r"(r0) : "memory")

/* Draws an effect of the Evil Pigs made of a quad. */
void drawEvilPigEffectKind21(TObj *o)
{
    int m;
    char *vb4;
    char *vbc;
    char *vc4;
    char *vcc;
    unsigned char *p;
    unsigned char *q;

    getBaseMatrix(&OBJECT_MATRIX);
    FUN_8006481c(o->d8c, &OBJECT_MATRIX);
    FUN_800644dc(o->d84, &OBJECT_MATRIX);
    FUN_8006467c(o->d88, &OBJECT_MATRIX);
    WORK_VEC_B.vx = o->a.p.whole;
    WORK_VEC_B.vy = o->y.p.whole;
    WORK_VEC_B.vz = o->b.p.whole;
    FUN_8006395c(&VIEW_CAMERA.m, &OBJECT_MATRIX, &D_1f800000);
    FUN_80063bcc(&WORK_VEC_B, D_1f800000.t);
    D_1f800000.t[0] += VIEW_CAMERA.m.t[0];
    D_1f800000.t[1] += VIEW_CAMERA.m.t[1];
    D_1f800000.t[2] += VIEW_CAMERA.m.t[2];
    FUN_80063ddc(&D_1f800000);
    FUN_80063e6c(&D_1f800000);
    p = (unsigned char *)NEXT_PRIM;
    p[7] = 0x3b;
    {
        unsigned short c = o->w74;
        p[6] = c;
        p[4] = p[5] = (unsigned char)c / 3;
    }
    {
        unsigned short c = o->w76;
        p[0xe] = c;
        p[0xc] = p[0xd] = (unsigned char)c / 3;
    }
    {
        unsigned short c = o->w78;
        p[0x16] = c;
        p[0x14] = p[0x15] = (unsigned char)c / 3;
    }
    {
        unsigned short c = o->w7a;
        p[0x1e] = c;
        p[0x1c] = p[0x1d] = (unsigned char)c / 3;
    }
    vb4 = (char *)o + 0xb4;
    vbc = (char *)o + 0xbc;
    vcc = (char *)o + 0xcc;
    vc4 = (char *)o + 0xc4;
    gte_ldv3(vb4, vbc, vc4);
    gte_rtpt();
    gte_stsxy3_g4(p);
    gte_ldv0(vcc);
    gte_rtps();
    gte_avsz4();
    gte_stotz(&LZ_FILE_CTRL);
    gte_stsxy(p + 0x20);
    insertPrimWithBias(p, SPAD.i1e0 + 0x10, LZ_FILE_CTRL, (signed char)o->b0f, 0x8000000);
    NEXT_PRIM += 0x24;
    q = (unsigned char *)NEXT_PRIM;
    if (GetGraphType() == 1) m = 0x80;
    else if (GetGraphType() == 2) m = 0x80;
    else m = 0x20;
    SetDrawMode(q, 0, 0, m, 0);
    AddPrim((int *)SPAD.i1e0 + (LZ_FILE_CTRL + 4) + (signed char)o->b0f, q);
    NEXT_PRIM += 0xc;
}
#endif
