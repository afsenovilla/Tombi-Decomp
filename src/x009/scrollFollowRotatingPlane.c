// FUNC 80116bd0 512 X009
// MATCHING 80116bd0 512
// VERSION SLPS_01144 x09 80115E8C 512
// VERSION SCUS_94236 x09 80115F20 512
#if defined(VERSION_SLPS_01144)
#include "spad.h"
typedef struct { short m[3][3]; short pad; int t[3]; } MAT;
typedef struct { unsigned short frac; short whole; } FP;
typedef union { int raw; FP p; } FX;
typedef struct { MAT m; FX pos[6]; } CAM;
typedef struct { short vx, vy, vz, pad; } SVEC;
typedef struct O { char p0[5]; unsigned char step; char p6[2]; int w08; int w0c; int w10; char p1[0x20-0x14]; int w20; int w24;
  char p2[0x34-0x28]; int *d34; int *d38; char p3[0x78-0x3c]; int w78; int w7c; } O;
extern CAM VIEW_CAMERA;
#define CAMP (&VIEW_CAMERA)
extern SVEC WORK_VEC_A;
extern SVEC WORK_VEC_B;
extern void getBaseMatrix(MAT *);
extern void RotMatrixY(long, MAT *);
extern void RotMatrixX(long, MAT *);
extern void ApplyMatrixSV(MAT *, SVEC *, SVEC *);

/* Camera that follows the turning platform. */
void scrollFollowRotatingPlane(O *o)
{
    if (o->step == 0) {
        o->step++;
        SPAD.se6 = -0x42;
        o->w78 = 0x400;
        o->w7c = -0x5a00;
        SPAD.sea = -0x164;
    }
    o->w08 = *o->d34 - 0xa00000;
    o->w0c = CAMP->pos[4].raw + 0x780000;
    o->w10 = *o->d38;
    getBaseMatrix(&CAMP->m);
    RotMatrixY(o->w24 + (o->w7c << 4) / 360, &CAMP->m);
    RotMatrixX(o->w20 + (o->w78 << 4) / 360, &CAMP->m);
    CAMP->m.t[0] = -CAMP->pos[0].p.whole;
    CAMP->m.t[1] = -CAMP->pos[1].p.whole;
    CAMP->m.t[2] = -CAMP->pos[2].p.whole;
    WORK_VEC_A.vx = -CAMP->pos[3].p.whole;
    WORK_VEC_A.vy = -CAMP->pos[4].p.whole;
    WORK_VEC_A.vz = -CAMP->pos[5].p.whole;
    ApplyMatrixSV(&CAMP->m, &WORK_VEC_A, &WORK_VEC_B);
    CAMP->m.t[0] += WORK_VEC_B.vx;
    CAMP->m.t[1] += WORK_VEC_B.vy;
    CAMP->m.t[2] += WORK_VEC_B.vz;
}
#elif defined(VERSION_SCUS_94236)
// USA version of PAL x009 80116BD0 (scrollFollowRotatingPlane.c): SLPS_01144 branch of src/x009/scrollFollowRotatingPlane.c [-O2 -G0] (tools/demo_sweep.py)
#include "spad.h"
typedef struct { short m[3][3]; short pad; int t[3]; } MAT;
typedef struct { unsigned short frac; short whole; } FP;
typedef union { int raw; FP p; } FX;
typedef struct { MAT m; FX pos[6]; } CAM;
typedef struct { short vx, vy, vz, pad; } SVEC;
typedef struct O { char p0[5]; unsigned char step; char p6[2]; int w08; int w0c; int w10; char p1[0x20-0x14]; int w20; int w24;
  char p2[0x34-0x28]; int *d34; int *d38; char p3[0x78-0x3c]; int w78; int w7c; } O;
extern CAM VIEW_CAMERA;
#define CAMP (&VIEW_CAMERA)
extern SVEC WORK_VEC_A;
extern SVEC WORK_VEC_B;
extern void getBaseMatrix(MAT *);
extern void RotMatrixY(long, MAT *);
extern void RotMatrixX(long, MAT *);
extern void ApplyMatrixSV(MAT *, SVEC *, SVEC *);

/* Camera that follows the turning platform. */
void scrollFollowRotatingPlane(O *o)
{
    if (o->step == 0) {
        o->step++;
        SPAD.se6 = -0x42;
        o->w78 = 0x400;
        o->w7c = -0x5a00;
        SPAD.sea = -0x164;
    }
    o->w08 = *o->d34 - 0xa00000;
    o->w0c = CAMP->pos[4].raw + 0x780000;
    o->w10 = *o->d38;
    getBaseMatrix(&CAMP->m);
    RotMatrixY(o->w24 + (o->w7c << 4) / 360, &CAMP->m);
    RotMatrixX(o->w20 + (o->w78 << 4) / 360, &CAMP->m);
    CAMP->m.t[0] = -CAMP->pos[0].p.whole;
    CAMP->m.t[1] = -CAMP->pos[1].p.whole;
    CAMP->m.t[2] = -CAMP->pos[2].p.whole;
    WORK_VEC_A.vx = -CAMP->pos[3].p.whole;
    WORK_VEC_A.vy = -CAMP->pos[4].p.whole;
    WORK_VEC_A.vz = -CAMP->pos[5].p.whole;
    ApplyMatrixSV(&CAMP->m, &WORK_VEC_A, &WORK_VEC_B);
    CAMP->m.t[0] += WORK_VEC_B.vx;
    CAMP->m.t[1] += WORK_VEC_B.vy;
    CAMP->m.t[2] += WORK_VEC_B.vz;
}
#else
#include "spad.h"
typedef struct { short m[3][3]; short pad; int t[3]; } MAT;
typedef struct { unsigned short frac; short whole; } FP;
typedef union { int raw; FP p; } FX;
typedef struct { MAT m; FX pos[6]; } CAM;
typedef struct { short vx, vy, vz, pad; } SVEC;
typedef struct O { char p0[5]; unsigned char step; char p6[2]; int w08; int w0c; int w10; char p1[0x20-0x14]; int w20; int w24;
  char p2[0x34-0x28]; int *d34; int *d38; char p3[0x78-0x3c]; int w78; int w7c; } O;
extern CAM VIEW_CAMERA;
#define CAMP (&VIEW_CAMERA)
extern SVEC WORK_VEC_A;
extern SVEC WORK_VEC_B;
extern void getBaseMatrix(MAT *);
extern void RotMatrixY(long, MAT *);
extern void RotMatrixX(long, MAT *);
extern void ApplyMatrixSV(MAT *, SVEC *, SVEC *);

/* Camera that follows the turning platform. */
void scrollFollowRotatingPlane(O *o)
{
    if (o->step == 0) {
        o->step++;
        SPAD.se6 = -0x42;
        o->w78 = 0x400;
        o->w7c = -0x5a00;
        SPAD.sea = -0x164;
    }
    o->w08 = *o->d34 - 0xa00000;
    o->w0c = CAMP->pos[4].raw + 0x800000;
    o->w10 = *o->d38;
    getBaseMatrix(&CAMP->m);
    RotMatrixY(o->w24 + (o->w7c << 4) / 360, &CAMP->m);
    RotMatrixX(o->w20 + (o->w78 << 4) / 360, &CAMP->m);
    CAMP->m.t[0] = -CAMP->pos[0].p.whole;
    CAMP->m.t[1] = -CAMP->pos[1].p.whole;
    CAMP->m.t[2] = -CAMP->pos[2].p.whole;
    WORK_VEC_A.vx = -CAMP->pos[3].p.whole;
    WORK_VEC_A.vy = -CAMP->pos[4].p.whole;
    WORK_VEC_A.vz = -CAMP->pos[5].p.whole;
    ApplyMatrixSV(&CAMP->m, &WORK_VEC_A, &WORK_VEC_B);
    CAMP->m.t[0] += WORK_VEC_B.vx;
    CAMP->m.t[1] += WORK_VEC_B.vy;
    CAMP->m.t[2] += WORK_VEC_B.vz;
}
#endif
