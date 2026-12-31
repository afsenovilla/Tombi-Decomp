// VERSION SLPM_80165 slpm80165 800467DC 476
#if defined(VERSION_SLPM_80165)
// Demo version of PAL main0 80057470 (drawObjectModelRotated.c): scales the matrix by the object's +0x74 vector, then calls
// func_8003F160.
#include "TOBJ.H"
typedef struct { short m[3][3]; long t[3]; } MATRIX;
typedef struct { short vx, vy, vz, pad; } SVECTOR;
typedef struct { long vx, vy, vz, pad; } VECTOR;
extern MATRIX DAT_1f800000, DAT_1f800020, DAT_1f8000c0;
extern SVECTOR DAT_1f800060, DAT_1f800068;
extern unsigned short DAT_1f8001c8;
extern int DAT_1f8001e0;
extern void getBaseMatrix(MATRIX *);
extern MATRIX *RotMatrix(SVECTOR *, MATRIX *);
extern MATRIX *MulMatrix0(MATRIX *, MATRIX *, MATRIX *);
extern VECTOR *ApplyRotMatrix(SVECTOR *, long *);
extern void SetRotMatrix(MATRIX *);
extern void SetTransMatrix(MATRIX *);
extern void drawModel(int, int, TObj *, int);

extern VECTOR D_1F800040;
extern MATRIX *ScaleMatrix(MATRIX *, VECTOR *);
extern void func_8003F160(TObj *, int);

/* Draws the object's model rotated by its three angles, exchanging X and Z when the room swaps its axes. */
void drawObjectModelRotated(TObj *o)
{
    getBaseMatrix(&DAT_1f800020);
    switch (DAT_1f8001c8 & 1) {
    case 0:
        DAT_1f800060.vx = o->d84;
        DAT_1f800060.vy = o->d88;
        DAT_1f800060.vz = o->d8c;
        break;
    case 1:
        DAT_1f800060.vx = o->d8c;
        DAT_1f800060.vy = o->d88;
        DAT_1f800060.vz = o->d84;
        break;
    }
    RotMatrix(&DAT_1f800060, &DAT_1f800020);
    DAT_1f800068.vx = o->a.p.whole;
    DAT_1f800068.vy = o->y.p.whole;
    DAT_1f800068.vz = o->b.p.whole;
    MulMatrix0(&DAT_1f8000c0, &DAT_1f800020, &DAT_1f800000);
    ApplyRotMatrix(&DAT_1f800068, DAT_1f800000.t);
    DAT_1f800000.t[0] += DAT_1f8000c0.t[0];
    DAT_1f800000.t[1] += DAT_1f8000c0.t[1];
    DAT_1f800000.t[2] += DAT_1f8000c0.t[2];
    D_1F800040.vx = *(short *)((char *)o + 0x74);
    D_1F800040.vy = *(short *)((char *)o + 0x76);
    D_1F800040.vz = *(short *)((char *)o + 0x78);
    ScaleMatrix(&DAT_1f800000, &D_1F800040);
    SetRotMatrix(&DAT_1f800000);
    SetTransMatrix(&DAT_1f800000);
    drawModel(o->da0, (int)&((struct { char pad[0x10]; int a[1]; } *)DAT_1f8001e0)->a[(signed char)o->b0f], o, o->ba4);
    func_8003F160(o, 0);
}
#endif
