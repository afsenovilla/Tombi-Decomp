// FUNC 800f2ca8 168 I0NFO2
// MATCHING 800f2ca8 168
#include "TOBJ.H"
extern void freeObjectLayer2(TObj *o);
extern void ObjCullRegister(TObj *o);
extern void topdownA11ActorStep(TObj *o);
extern void topdownA11ActorInit(TObj *o);

/* Handler of a character of Lumberjack Town, seen from above. */
void topdownA11ActorHandler(TObj *o)
{
    switch (o->b04) {
    case 0:
        topdownA11ActorInit(o);
        break;
    case 1:
        ObjCullRegister(o);
        topdownA11ActorStep(o);
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
