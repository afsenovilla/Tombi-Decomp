// FUNC 80119e08 392 X003
// MATCHING 80119e08 392
#include "TOBJ.H"
typedef struct { short vx, vy, vz, pad; } SVECTOR;
typedef struct { long vx, vy, vz, pad; } VECTOR;
typedef struct { short m[3][3]; long t[3]; } MATRIX;

extern unsigned int FUN_8001f9e0(void); /* Rand */
extern short FUN_8001fe0c(unsigned char, int); /* MulNegSin */
extern void FUN_8006424c(SVECTOR *, MATRIX *); /* RotMatrix */
extern void FUN_80063a6c(MATRIX *, VECTOR *, VECTOR *); /* ApplyMatrixLV */
extern void FUN_800202b4(TObj *); /* ObjCullRegister */

/* Swings a link of a chain and places it at the end of the previous one. */
void chainSwingStep(TObj *o)
{
    TObj *p;
    VECTOR in;
    VECTOR out;
    SVECTOR v;
    MATRIX m;

    switch (o->step) {
    case 0:
        o->velH = 0;
        if (o->subtype == 0)
            o->step++;
        break;
    case 1:
        if (o->d90 == 0)
            o->velX += FUN_8001f9e0() & 0x1f;
        else {
            p = (TObj *)o->d90;
            o->velX = p->velX;
        }
        o->velH = FUN_8001fe0c(o->velX, 0x1000);
        o->d8c = (o->velH >> 8) & 0xfff;
        break;
    }
    if (o->d90 != 0) {
        p = (TObj *)o->d90;
        v.vx = 0;
        v.vy = 0;
        v.vz = o->d8c;
        FUN_8006424c(&v, &m);
        in.vx = o->d30;
        in.vy = o->d34;
        in.vz = o->d38;
        FUN_80063a6c(&m, &in, &out);
        o->a.raw = p->a.raw + out.vx;
        o->y.raw = p->y.raw + out.vy;
        o->b.raw = p->b.raw + out.vz;
        if (o->d94 == 0)
            o->d8c = FUN_8001fe0c(o->velH, 0x40);
    }
    FUN_800202b4(o);
}
