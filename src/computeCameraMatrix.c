// FUNC 8002757c 416 MAIN0
// MATCHING 8002757c 416
// VERSION SLPS_01144 slps01144 80028398 416
// VERSION BETA_980203 beta980203 800298D4 416
// VERSION SCUS_94236 scus94236 8002A0A0 416
#if defined(VERSION_SLPS_01144)
typedef struct { short m[3][3]; short pad; int t[3]; } MAT;
typedef struct { unsigned short frac; short whole; } FP;
typedef union { int raw; FP p; } FX;
typedef struct { MAT m; FX pos[6]; } CAM;
typedef struct { short vx, vy, vz, pad; } SVEC;
typedef struct O { char p0[8]; int w08; int w0c; int w10; char p1[0x20-0x14]; int w20; int w24;
  char p2[0x34-0x28]; int *d34; int *d38; char p3[0x78-0x3c]; int w78; int w7c; } O;
extern CAM VIEW_CAMERA;
#define CAMP (&VIEW_CAMERA)
extern SVEC WORK_VEC_A;
extern SVEC WORK_VEC_B;
extern void getBaseMatrix(MAT *);
extern void RotMatrixY(long, MAT *);
extern void RotMatrixX(long, MAT *);
extern void ApplyMatrixSV(MAT *, SVEC *, SVEC *);

/* Builds the camera matrix from the camera's position, angles and shake. */
void computeCameraMatrix(O *o)
{
    o->w08 = *o->d34 - 0xa00000;
    o->w0c = CAMP->pos[4].raw + 0x780000;
    o->w10 = *o->d38;
    getBaseMatrix(&CAMP->m);
    RotMatrixY((((o->w24 >> 8) + (o->w7c >> 8)) << 12) / 360, &CAMP->m);
    RotMatrixX((((o->w20 >> 8) + (o->w78 >> 8)) << 12) / 360, &CAMP->m);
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
#elif defined(VERSION_BETA_980203)
// Beta version of PAL main0 8002757C (computeCameraMatrix.c): SLPS_01144 branch of src/computeCameraMatrix.c [-O2 -G0] (tools/demo_sweep.py)
typedef struct { short m[3][3]; short pad; int t[3]; } MAT;
typedef struct { unsigned short frac; short whole; } FP;
typedef union { int raw; FP p; } FX;
typedef struct { MAT m; FX pos[6]; } CAM;
typedef struct { short vx, vy, vz, pad; } SVEC;
typedef struct O { char p0[8]; int w08; int w0c; int w10; char p1[0x20-0x14]; int w20; int w24;
  char p2[0x34-0x28]; int *d34; int *d38; char p3[0x78-0x3c]; int w78; int w7c; } O;
extern CAM VIEW_CAMERA;
#define CAMP (&VIEW_CAMERA)
extern SVEC WORK_VEC_A;
extern SVEC WORK_VEC_B;
extern void getBaseMatrix(MAT *);
extern void RotMatrixY(long, MAT *);
extern void RotMatrixX(long, MAT *);
extern void ApplyMatrixSV(MAT *, SVEC *, SVEC *);

/* Builds the camera matrix from the camera's position, angles and shake. */
void computeCameraMatrix(O *o)
{
    o->w08 = *o->d34 - 0xa00000;
    o->w0c = CAMP->pos[4].raw + 0x780000;
    o->w10 = *o->d38;
    getBaseMatrix(&CAMP->m);
    RotMatrixY((((o->w24 >> 8) + (o->w7c >> 8)) << 12) / 360, &CAMP->m);
    RotMatrixX((((o->w20 >> 8) + (o->w78 >> 8)) << 12) / 360, &CAMP->m);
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
// USA version of PAL main0 8002757C (computeCameraMatrix.c): SLPS_01144 branch of src/computeCameraMatrix.c [-O2 -G0] (tools/demo_sweep.py)
typedef struct { short m[3][3]; short pad; int t[3]; } MAT;
typedef struct { unsigned short frac; short whole; } FP;
typedef union { int raw; FP p; } FX;
typedef struct { MAT m; FX pos[6]; } CAM;
typedef struct { short vx, vy, vz, pad; } SVEC;
typedef struct O { char p0[8]; int w08; int w0c; int w10; char p1[0x20-0x14]; int w20; int w24;
  char p2[0x34-0x28]; int *d34; int *d38; char p3[0x78-0x3c]; int w78; int w7c; } O;
extern CAM VIEW_CAMERA;
#define CAMP (&VIEW_CAMERA)
extern SVEC WORK_VEC_A;
extern SVEC WORK_VEC_B;
extern void getBaseMatrix(MAT *);
extern void RotMatrixY(long, MAT *);
extern void RotMatrixX(long, MAT *);
extern void ApplyMatrixSV(MAT *, SVEC *, SVEC *);

/* Builds the camera matrix from the camera's position, angles and shake. */
void computeCameraMatrix(O *o)
{
    o->w08 = *o->d34 - 0xa00000;
    o->w0c = CAMP->pos[4].raw + 0x780000;
    o->w10 = *o->d38;
    getBaseMatrix(&CAMP->m);
    RotMatrixY((((o->w24 >> 8) + (o->w7c >> 8)) << 12) / 360, &CAMP->m);
    RotMatrixX((((o->w20 >> 8) + (o->w78 >> 8)) << 12) / 360, &CAMP->m);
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
typedef struct { short m[3][3]; short pad; int t[3]; } MAT;
typedef struct { unsigned short frac; short whole; } FP;
typedef union { int raw; FP p; } FX;
typedef struct { MAT m; FX pos[6]; } CAM;
typedef struct { short vx, vy, vz, pad; } SVEC;
typedef struct O { char p0[8]; int w08; int w0c; int w10; char p1[0x20-0x14]; int w20; int w24;
  char p2[0x34-0x28]; int *d34; int *d38; char p3[0x78-0x3c]; int w78; int w7c; } O;
extern CAM VIEW_CAMERA;
#define CAMP (&VIEW_CAMERA)
extern SVEC WORK_VEC_A;
extern SVEC WORK_VEC_B;
extern void getBaseMatrix(MAT *);
extern void RotMatrixY(long, MAT *);
extern void RotMatrixX(long, MAT *);
extern void ApplyMatrixSV(MAT *, SVEC *, SVEC *);

/* Builds the camera matrix from the camera's position, angles and shake. */
void computeCameraMatrix(O *o)
{
    o->w08 = *o->d34 - 0xa00000;
    o->w0c = CAMP->pos[4].raw + 0x800000;
    o->w10 = *o->d38;
    getBaseMatrix(&CAMP->m);
    RotMatrixY((((o->w24 >> 8) + (o->w7c >> 8)) << 12) / 360, &CAMP->m);
    RotMatrixX((((o->w20 >> 8) + (o->w78 >> 8)) << 12) / 360, &CAMP->m);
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
