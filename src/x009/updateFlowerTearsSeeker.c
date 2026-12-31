// FUNC 801294b4 168 X009
// MATCHING 801294b4 168
#include "TOBJ.H"
extern void initFlowerTearsSeeker(TObj *);
extern int ObjCullRegister(TObj *);
extern void stepFlowerTearsSeekerTalk(TObj *);
extern void freeObjectLayer2(TObj *);

/* Handler of the character who looks for the flower tears. */
void updateFlowerTearsSeeker(TObj *o)
{
    switch (o->b04) {
    case 0:
        initFlowerTearsSeeker(o);
        break;
    case 1:
        ObjCullRegister(o);
        stepFlowerTearsSeekerTalk(o);
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
