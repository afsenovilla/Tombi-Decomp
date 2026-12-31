// FUNC 800577b8 496 MAIN0
// MATCHING 800577b8 496
#include "TOBJ.H"
typedef struct { short m[3][3]; long t[3]; } MATRIX;
typedef struct { long vx, vy, vz, pad; } VECTOR;
typedef struct { short vx, vy, vz, pad; } SVECTOR;
extern MATRIX DAT_1f800000;
extern MATRIX OBJECT_MATRIX;
extern VECTOR OBJECT_SCALE;
extern SVECTOR WORK_VEC_A;
extern SVECTOR WORK_VEC_B;
extern MATRIX VIEW_CAMERA;
extern unsigned short SPAWN_AXIS_SWAP;
extern char *CURRENT_OT;
extern void getBaseMatrix(MATRIX *);
extern void RotMatrixZ(long, MATRIX *);
extern void RotMatrixX(long, MATRIX *);
extern void RotMatrixY(long, MATRIX *);
extern void MulMatrix0(MATRIX *, MATRIX *, MATRIX *);
extern void ApplyRotMatrix(SVECTOR *, long *);
extern void ScaleMatrix(MATRIX *, VECTOR *);
extern void SetRotMatrix(MATRIX *);
extern void SetTransMatrix(MATRIX *);
extern void drawModel(int, char *, TObj *, int);

/* Draws the object's model rotated by its three angles and scaled in each axis. */
void drawObjectModelRotScaled(TObj *o)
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
    OBJECT_SCALE.vx = o->w74;
    OBJECT_SCALE.vy = o->w76;
    OBJECT_SCALE.vz = o->w78;
    RotMatrixZ(o->d8c, &OBJECT_MATRIX);
    RotMatrixX(o->d84, &OBJECT_MATRIX);
    RotMatrixY(o->d88, &OBJECT_MATRIX);
    WORK_VEC_B.vx = o->a.p.whole;
    WORK_VEC_B.vy = o->y.p.whole;
    WORK_VEC_B.vz = o->b.p.whole;
    MulMatrix0(&VIEW_CAMERA, &OBJECT_MATRIX, &DAT_1f800000);
    ApplyRotMatrix(&WORK_VEC_B, DAT_1f800000.t);
    DAT_1f800000.t[0] += VIEW_CAMERA.t[0];
    DAT_1f800000.t[1] += VIEW_CAMERA.t[1];
    DAT_1f800000.t[2] += VIEW_CAMERA.t[2];
    ScaleMatrix(&DAT_1f800000, &OBJECT_SCALE);
    SetRotMatrix(&DAT_1f800000);
    SetTransMatrix(&DAT_1f800000);
    drawModel(o->da0, CURRENT_OT + ((signed char)o->b0f * 4 + 0x10), o, o->ba4);
}
