// FUNC 80119940 168 X011
// MATCHING 80119940 168
#include "TOBJ.H"
extern void initFactoryNpc(TObj *);
extern int ObjCullRegister(TObj *);
extern void stepFactoryNpcTalk(TObj *);
extern void freeObjectLayer2(TObj *);

/* Handler of the characters of the factory. */
void updateFactoryNpc(TObj *o)
{
    switch (o->b04) {
    case 0:
        initFactoryNpc(o);
        break;
    case 1:
        ObjCullRegister(o);
        stepFactoryNpcTalk(o);
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
