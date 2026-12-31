// FUNC 8011b270 180 X003
// MATCHING 8011b270 180
#include "TOBJ.H"
extern int ObjCullRegister(TObj *);
extern void hitWobbleObjectStep(TObj *);
extern void ObjFreeDup(TObj *);

/* Handler of an object that wobbles when it is hit. */
void updateHitWobbleObject(TObj *o)
{
    switch (o->b04) {
    case 0:
        o->b04++;
        o->box0 = 0xd;
        o->box1 = 0x1c;
        o->box2 = 0;
        o->box3 = 0x2e;
        o->b68 = 0;
        break;
    case 1:
        ObjCullRegister(o);
        hitWobbleObjectStep(o);
        o->b68 = 0;
        break;
    case 2:
        break;
    case 3:
        ObjFreeDup(o);
        break;
    }
}
