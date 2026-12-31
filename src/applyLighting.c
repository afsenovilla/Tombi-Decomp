// FUNC 80022044 272 MAIN0
// MATCHING 80022044 272
typedef struct { short m[3][3]; int t[3]; } MATRIX;
typedef struct { short vx, vy, vz, pad; } SVECTOR;
typedef struct { int vx, vy, vz; } VECTOR;
typedef struct {
    MATRIX m;       /* 0x00 */
    MATRIX cm;      /* 0x20 */
    unsigned char r, g, b, p43;
    short s44, s46;
} OB;
extern MATRIX BASE_MATRIX;
extern void SetFarColor(int r, int g, int b);
extern void SetBackColor(int r, int g, int b);
extern void SetColorMatrix(MATRIX *m);
extern void RotMatrixX(int a, OB *o);
extern void RotMatrixY(int a, OB *o);
extern void ApplyMatrix(OB *o, SVECTOR *v, VECTOR *r);
extern void SetFogNear(int a, int b);

/* Loads the GTE's colours, the light colour matrix and a light direction rotated by the object's two
 * angles. */
void applyLighting(OB *o)
{
    SVECTOR v;
    VECTOR r;
    SetFarColor(0xff, 0xff, 0xff);
    SetBackColor(o->r, o->g, o->b);
    SetColorMatrix(&o->cm);
    o->m = BASE_MATRIX;
    RotMatrixX(o->s44, o);
    RotMatrixY(o->s46, o);
    v.vx = 0;
    v.vy = 0x1000;
    v.vz = 0;
    ApplyMatrix(o, &v, &r);
    o->m.m[0][0] = r.vx;
    o->m.m[0][1] = r.vy;
    o->m.m[0][2] = r.vz;
    o->m.m[1][0] = 0;
    o->m.m[1][1] = 0;
    o->m.m[1][2] = 0;
    o->m.m[2][0] = 0;
    o->m.m[2][1] = 0;
    o->m.m[2][2] = 0;
    SetFogNear(0x118, 0x220);
}
