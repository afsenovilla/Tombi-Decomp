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
extern char *func_80022ABC(char *f, char *vtx, char *ot); /* modelDrawF3Lit */
extern char *func_80022C80(char *f, char *vtx, char *ot); /* modelDrawF4Lit */
extern char *func_80022EA8(char *f, char *vtx, char *ot); /* modelDrawG3Lit */
extern char *func_80023084(char *f, char *vtx, char *ot); /* modelDrawG4Lit */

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
        m = func_80022ABC((char *)o->da0 + 0x10, (char *)o->da0 + 0x14, ot);
        m = func_80022C80(m, m + 4, ot);
        m = func_80022EA8(m, m + 4, ot);
        func_80023084(m, m + 4, ot);
        i++;
    } while (i < 8);
}
