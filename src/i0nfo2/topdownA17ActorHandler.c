// FUNC 800f528c 168 I0NFO2
// MATCHING 800f528c 168
#include "TOBJ.H"
extern void freeObjectLayer2(TObj *o);
extern void ObjCullRegister(TObj *o);
extern void topdownA17ActorStep(TObj *o);
extern void topdownA17ActorInit(TObj *o);

/* Handler of a character of Iron Town, seen from above. */
void topdownA17ActorHandler(TObj *o)
{
    switch (o->b04) {
    case 0:
        topdownA17ActorInit(o);
        break;
    case 1:
        ObjCullRegister(o);
        topdownA17ActorStep(o);
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
