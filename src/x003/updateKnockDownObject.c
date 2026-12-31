// FUNC 8011afc8 240 X003
// MATCHING 8011afc8 240
#include "TOBJ.H"
typedef struct { unsigned char a, b, c; } T3;
extern T3 D_80135A6C[];
extern int ObjCullRegister(TObj *);
extern void knockDownObjectStep(TObj *);
extern void ObjFreeDup(TObj *);

/* Handler of an object that can be knocked down. */
void updateKnockDownObject(TObj *o)
{
    switch (o->b04) {
    case 0:
        o->b04++;
        o->box0 = D_80135A6C[o->subtype].a;
        o->box1 = D_80135A6C[o->subtype].b;
        o->box3 = o->box2 = D_80135A6C[o->subtype].c;
        break;
    case 1:
        ObjCullRegister(o);
        knockDownObjectStep(o);
        o->b69 = 0;
        break;
    case 2:
        break;
    case 3:
        ObjFreeDup(o);
        break;
    }
}
