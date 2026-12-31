// FUNC 800e87a0 476 G0OVER
// MATCHING 800e87a0 476
#include "TOBJ.H"
#include "camera.h"
typedef struct { short m[3][3]; long t[3]; } MATRIX;
typedef struct { short vx, vy, vz, pad; } SVECTOR;
typedef struct { TObj o; char pad[0x14]; } GObj; /* 0xD4 bytes */
extern GObj OBJECT_POOL[];
extern MATRIX D_1F800000, OBJECT_MATRIX;
extern SVECTOR WORK_VEC_A, WORK_VEC_B;
extern char *CURRENT_OT;
extern void getBaseMatrix(MATRIX *);
extern MATRIX *RotMatrix(SVECTOR *, MATRIX *);
extern MATRIX *MulMatrix0(MATRIX *, MATRIX *, MATRIX *);
extern void ApplyRotMatrix(SVECTOR *, long *);
extern void SetRotMatrix(MATRIX *);
extern void SetTransMatrix(MATRIX *);
extern char *modelDrawF3Lit(char *f, char *vtx, char *ot);
extern char *modelDrawF4Lit(char *f, char *vtx, char *ot);
extern char *modelDrawG3Lit(char *f, char *vtx, char *ot);
extern char *modelDrawG4Lit(char *f, char *vtx, char *ot);

/* Draws the eight 3D letters of GAME OVER. */
void gameOverDrawLetters(void)
{
    short i;
    TObj *o;
    char *m;
    char *ot;

    i = 0;
    do {
        o = &OBJECT_POOL[i].o;
        getBaseMatrix(&OBJECT_MATRIX);
        WORK_VEC_A.vx = o->d84;
        WORK_VEC_A.vy = o->d88;
        WORK_VEC_A.vz = o->d8c;
        RotMatrix(&WORK_VEC_A, &OBJECT_MATRIX);
        WORK_VEC_B.vx = o->a.p.whole;
        WORK_VEC_B.vy = o->y.p.whole;
        WORK_VEC_B.vz = o->b.p.whole;
        MulMatrix0(&VIEW_CAMERA.m, &OBJECT_MATRIX, &D_1F800000);
        ApplyRotMatrix(&WORK_VEC_B, D_1F800000.t);
        D_1F800000.t[0] += VIEW_CAMERA.m.t[0];
        D_1F800000.t[1] += VIEW_CAMERA.m.t[1];
        D_1F800000.t[2] += VIEW_CAMERA.m.t[2];
        SetRotMatrix(&D_1F800000);
        SetTransMatrix(&D_1F800000);
        ot = CURRENT_OT + 0x10;
        m = modelDrawF3Lit((char *)o->da0 + 0x10, (char *)o->da0 + 0x14, ot);
        m = modelDrawF4Lit(m, m + 4, ot);
        m = modelDrawG3Lit(m, m + 4, ot);
        modelDrawG4Lit(m, m + 4, ot);
        i++;
    } while (i < 8);
}
