// FUNC 80057bf0 276 MAIN0
// MATCHING 80057bf0 276
#include "raw7.h"
typedef struct { short m[3][3]; int t[3]; } MATRIX;
extern MATRIX M;
extern MATRIX VIEW_CAMERA;
extern short WORK_VEC_A[3];
extern void MulMatrix0(void *, void *, void *), SetRotMatrix(void *), ApplyRotMatrix(void *, void *), SetTransMatrix(void *), f1(int, int, void *, int, int);
extern char *CURRENT_OT;

/* Draws the object's deformed model (separate vertex block) with the matrix stored in the object. */
void drawObjectModelOwnMatrixVtx(char *o)
{
    WORK_VEC_A[0] = U16(o, 0x12);
    WORK_VEC_A[1] = U16(o, 0x16);
    WORK_VEC_A[2] = U16(o, 0x1a);
    MulMatrix0(&VIEW_CAMERA, o + 0x48, &M);
    ApplyRotMatrix(WORK_VEC_A, &M.t[0]);
    M.t[0] += VIEW_CAMERA.t[0];
    M.t[1] += VIEW_CAMERA.t[1];
    M.t[2] += VIEW_CAMERA.t[2];
    SetRotMatrix(&M);
    SetTransMatrix(&M);
    f1(S32(o, 0xa0), (int)(CURRENT_OT + ((S8(o, 0xf) << 2) + 0x10)), o, S32(o, 0xa8), U8(o, 0xa4));
}
