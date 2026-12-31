// FUNC 800579a8 316 MAIN0
// MATCHING 800579a8 316
// VERSION SLPS_01144 slps01144 8004ADE4 316
// VERSION BETA_980203 beta980203 8004C534 316
// VERSION SCUS_94236 scus94236 8004D7E0 316
#if defined(VERSION_SLPS_01144)
// Japanese version of PAL main0 800579A8 (drawObjectModelCameraFixed.c): 128 -> 120.
#include "raw7.h"
typedef struct { short m[3][3]; int t[3]; } MATRIX;
extern MATRIX M;
extern MATRIX OBJECT_MATRIX;
extern MATRIX B;
extern short WORK_VEC_A[3];
extern short WORK_VEC_B[3];
extern void f0(void *), RotMatrix(void *, void *), MulMatrix0(void *, void *, void *), SetRotMatrix(void *), ApplyRotMatrix(void *, void *), SetTransMatrix(void *), f1(int, int, char *);
extern char *CURRENT_OT;

/* Draws the object's rotated model at a fixed distance from the eye, ignoring the camera. */
void drawObjectModelCameraFixed(char *o)
{
    f0(&OBJECT_MATRIX);
    f0(&B);
    WORK_VEC_A[0] = S32(o, 0x84);
    WORK_VEC_A[1] = S32(o, 0x88);
    WORK_VEC_A[2] = S32(o, 0x8c);
    RotMatrix(WORK_VEC_A, &OBJECT_MATRIX);
    WORK_VEC_B[0] = U16(o, 0x12);
    WORK_VEC_B[1] = U16(o, 0x16);
    WORK_VEC_B[2] = U16(o, 0x1a);
    MulMatrix0(&B, &OBJECT_MATRIX, &M);
    ApplyRotMatrix(WORK_VEC_B, &M.t[0]);
    M.t[0] += -0xa0;
    M.t[1] += 0x78;
    M.t[2] += 0x220;
    SetRotMatrix(&M);
    SetTransMatrix(&M);
    f1(S32(o, 0xa0), (int)(CURRENT_OT + ((S8(o, 0xf) << 2) + 0x10)), o);
}
#elif defined(VERSION_BETA_980203)
// Beta version of PAL main0 800579A8 (drawObjectModelCameraFixed.c): SLPS_01144 branch of src/drawObjectModelCameraFixed.c [-O2 -G0] (tools/demo_sweep.py)
// Japanese version of PAL main0 800579A8 (drawObjectModelCameraFixed.c): 128 -> 120.
#include "raw7.h"
typedef struct { short m[3][3]; int t[3]; } MATRIX;
extern MATRIX M;
extern MATRIX OBJECT_MATRIX;
extern MATRIX B;
extern short WORK_VEC_A[3];
extern short WORK_VEC_B[3];
extern void f0(void *), RotMatrix(void *, void *), MulMatrix0(void *, void *, void *), SetRotMatrix(void *), ApplyRotMatrix(void *, void *), SetTransMatrix(void *), f1(int, int, char *);
extern char *CURRENT_OT;

/* Draws the object's rotated model at a fixed distance from the eye, ignoring the camera. */
void drawObjectModelCameraFixed(char *o)
{
    f0(&OBJECT_MATRIX);
    f0(&B);
    WORK_VEC_A[0] = S32(o, 0x84);
    WORK_VEC_A[1] = S32(o, 0x88);
    WORK_VEC_A[2] = S32(o, 0x8c);
    RotMatrix(WORK_VEC_A, &OBJECT_MATRIX);
    WORK_VEC_B[0] = U16(o, 0x12);
    WORK_VEC_B[1] = U16(o, 0x16);
    WORK_VEC_B[2] = U16(o, 0x1a);
    MulMatrix0(&B, &OBJECT_MATRIX, &M);
    ApplyRotMatrix(WORK_VEC_B, &M.t[0]);
    M.t[0] += -0xa0;
    M.t[1] += 0x78;
    M.t[2] += 0x220;
    SetRotMatrix(&M);
    SetTransMatrix(&M);
    f1(S32(o, 0xa0), (int)(CURRENT_OT + ((S8(o, 0xf) << 2) + 0x10)), o);
}
#elif defined(VERSION_SCUS_94236)
// USA version of PAL main0 800579A8 (drawObjectModelCameraFixed.c): SLPS_01144 branch of src/drawObjectModelCameraFixed.c [-O2 -G0] (tools/demo_sweep.py)
// Japanese version of PAL main0 800579A8 (drawObjectModelCameraFixed.c): 128 -> 120.
#include "raw7.h"
typedef struct { short m[3][3]; int t[3]; } MATRIX;
extern MATRIX M;
extern MATRIX OBJECT_MATRIX;
extern MATRIX B;
extern short WORK_VEC_A[3];
extern short WORK_VEC_B[3];
extern void f0(void *), RotMatrix(void *, void *), MulMatrix0(void *, void *, void *), SetRotMatrix(void *), ApplyRotMatrix(void *, void *), SetTransMatrix(void *), f1(int, int, char *);
extern char *CURRENT_OT;

/* Draws the object's rotated model at a fixed distance from the eye, ignoring the camera. */
void drawObjectModelCameraFixed(char *o)
{
    f0(&OBJECT_MATRIX);
    f0(&B);
    WORK_VEC_A[0] = S32(o, 0x84);
    WORK_VEC_A[1] = S32(o, 0x88);
    WORK_VEC_A[2] = S32(o, 0x8c);
    RotMatrix(WORK_VEC_A, &OBJECT_MATRIX);
    WORK_VEC_B[0] = U16(o, 0x12);
    WORK_VEC_B[1] = U16(o, 0x16);
    WORK_VEC_B[2] = U16(o, 0x1a);
    MulMatrix0(&B, &OBJECT_MATRIX, &M);
    ApplyRotMatrix(WORK_VEC_B, &M.t[0]);
    M.t[0] += -0xa0;
    M.t[1] += 0x78;
    M.t[2] += 0x220;
    SetRotMatrix(&M);
    SetTransMatrix(&M);
    f1(S32(o, 0xa0), (int)(CURRENT_OT + ((S8(o, 0xf) << 2) + 0x10)), o);
}
#else
#include "raw7.h"
typedef struct { short m[3][3]; int t[3]; } MATRIX;
extern MATRIX M;
extern MATRIX OBJECT_MATRIX;
extern MATRIX B;
extern short WORK_VEC_A[3];
extern short WORK_VEC_B[3];
extern void f0(void *), RotMatrix(void *, void *), MulMatrix0(void *, void *, void *), SetRotMatrix(void *), ApplyRotMatrix(void *, void *), SetTransMatrix(void *), f1(int, int, char *);
extern char *CURRENT_OT;

/* Draws the object's rotated model at a fixed distance from the eye, ignoring the camera. */
void drawObjectModelCameraFixed(char *o)
{
    f0(&OBJECT_MATRIX);
    f0(&B);
    WORK_VEC_A[0] = S32(o, 0x84);
    WORK_VEC_A[1] = S32(o, 0x88);
    WORK_VEC_A[2] = S32(o, 0x8c);
    RotMatrix(WORK_VEC_A, &OBJECT_MATRIX);
    WORK_VEC_B[0] = U16(o, 0x12);
    WORK_VEC_B[1] = U16(o, 0x16);
    WORK_VEC_B[2] = U16(o, 0x1a);
    MulMatrix0(&B, &OBJECT_MATRIX, &M);
    ApplyRotMatrix(WORK_VEC_B, &M.t[0]);
    M.t[0] += -0xa0;
    M.t[1] += 0x80;
    M.t[2] += 0x220;
    SetRotMatrix(&M);
    SetTransMatrix(&M);
    f1(S32(o, 0xa0), (int)(CURRENT_OT + ((S8(o, 0xf) << 2) + 0x10)), o);
}
#endif
