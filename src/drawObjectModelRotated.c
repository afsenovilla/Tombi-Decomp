// FUNC 80057470 416 MAIN0
// MATCHING 80057470 416
// VERSION SLPM_80165 slpm80165 80046484 428
#if defined(VERSION_SLPM_80165)
// Demo version of PAL main0 80057470 (drawObjectModelRotated.c): also calls func_8003F160(o, 0) at the end.
#include "TOBJ.H"
typedef struct { short m[3][3]; long t[3]; } MATRIX;
typedef struct { short vx, vy, vz, pad; } SVECTOR;
typedef struct { long vx, vy, vz, pad; } VECTOR;
extern MATRIX DAT_1f800000, OBJECT_MATRIX, VIEW_CAMERA;
extern SVECTOR WORK_VEC_A, WORK_VEC_B;
extern unsigned short SPAWN_AXIS_SWAP;
extern int CURRENT_OT;
extern void getBaseMatrix(MATRIX *);
extern MATRIX *RotMatrix(SVECTOR *, MATRIX *);
extern MATRIX *MulMatrix0(MATRIX *, MATRIX *, MATRIX *);
extern VECTOR *ApplyRotMatrix(SVECTOR *, long *);
extern void SetRotMatrix(MATRIX *);
extern void SetTransMatrix(MATRIX *);
extern void drawModel(int, int, TObj *, int);
extern void func_8003F160(TObj *, int);

/* Draws the object's model rotated by its three angles, exchanging X and Z when the room swaps its axes. */
void drawObjectModelRotated(TObj *o)
{
    getBaseMatrix(&OBJECT_MATRIX);
    switch (SPAWN_AXIS_SWAP & 1) {
    case 0:
        WORK_VEC_A.vx = o->d84;
        WORK_VEC_A.vy = o->d88;
        WORK_VEC_A.vz = o->d8c;
        break;
    case 1:
        WORK_VEC_A.vx = o->d8c;
        WORK_VEC_A.vy = o->d88;
        WORK_VEC_A.vz = o->d84;
        break;
    }
    RotMatrix(&WORK_VEC_A, &OBJECT_MATRIX);
    WORK_VEC_B.vx = o->a.p.whole;
    WORK_VEC_B.vy = o->y.p.whole;
    WORK_VEC_B.vz = o->b.p.whole;
    MulMatrix0(&VIEW_CAMERA, &OBJECT_MATRIX, &DAT_1f800000);
    ApplyRotMatrix(&WORK_VEC_B, DAT_1f800000.t);
    DAT_1f800000.t[0] += VIEW_CAMERA.t[0];
    DAT_1f800000.t[1] += VIEW_CAMERA.t[1];
    DAT_1f800000.t[2] += VIEW_CAMERA.t[2];
    SetRotMatrix(&DAT_1f800000);
    SetTransMatrix(&DAT_1f800000);
    drawModel(o->da0, (int)&((struct { char pad[0x10]; int a[1]; } *)CURRENT_OT)->a[(signed char)o->b0f], o, o->ba4);
    func_8003F160(o, 0);
}
#else
#include "TOBJ.H"
typedef struct { short m[3][3]; long t[3]; } MATRIX;
typedef struct { short vx, vy, vz, pad; } SVECTOR;
typedef struct { long vx, vy, vz, pad; } VECTOR;
extern MATRIX DAT_1f800000, OBJECT_MATRIX, VIEW_CAMERA;
extern SVECTOR WORK_VEC_A, WORK_VEC_B;
extern unsigned short SPAWN_AXIS_SWAP;
extern int CURRENT_OT;
extern void getBaseMatrix(MATRIX *);
extern MATRIX *RotMatrix(SVECTOR *, MATRIX *);
extern MATRIX *MulMatrix0(MATRIX *, MATRIX *, MATRIX *);
extern VECTOR *ApplyRotMatrix(SVECTOR *, long *);
extern void SetRotMatrix(MATRIX *);
extern void SetTransMatrix(MATRIX *);
extern void drawModel(int, int, TObj *, int);

/* Draws the object's model rotated by its three angles, exchanging X and Z when the room swaps its axes. */
void drawObjectModelRotated(TObj *o)
{
    getBaseMatrix(&OBJECT_MATRIX);
    switch (SPAWN_AXIS_SWAP & 1) {
    case 0:
        WORK_VEC_A.vx = o->d84;
        WORK_VEC_A.vy = o->d88;
        WORK_VEC_A.vz = o->d8c;
        break;
    case 1:
        WORK_VEC_A.vx = o->d8c;
        WORK_VEC_A.vy = o->d88;
        WORK_VEC_A.vz = o->d84;
        break;
    }
    RotMatrix(&WORK_VEC_A, &OBJECT_MATRIX);
    WORK_VEC_B.vx = o->a.p.whole;
    WORK_VEC_B.vy = o->y.p.whole;
    WORK_VEC_B.vz = o->b.p.whole;
    MulMatrix0(&VIEW_CAMERA, &OBJECT_MATRIX, &DAT_1f800000);
    ApplyRotMatrix(&WORK_VEC_B, DAT_1f800000.t);
    DAT_1f800000.t[0] += VIEW_CAMERA.t[0];
    DAT_1f800000.t[1] += VIEW_CAMERA.t[1];
    DAT_1f800000.t[2] += VIEW_CAMERA.t[2];
    SetRotMatrix(&DAT_1f800000);
    SetTransMatrix(&DAT_1f800000);
    drawModel(o->da0, (int)&((struct { char pad[0x10]; int a[1]; } *)CURRENT_OT)->a[(signed char)o->b0f], o, o->ba4);
}
#endif
