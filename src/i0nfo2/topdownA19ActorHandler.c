// FUNC 800f6b4c 168 I0NFO2
// MATCHING 800f6b4c 168
#include "TOBJ.H"
extern void freeObjectLayer2(TObj *o);
extern void ObjCullRegister(TObj *o);
extern void topdownA19ActorStep(TObj *o);
extern void topdownA19ActorInit(TObj *o);

/* Handler of a character of the Hidden Village, seen from above. */
void topdownA19ActorHandler(TObj *o)
{
    switch (o->b04) {
    case 0:
        topdownA19ActorInit(o);
        break;
    case 1:
        ObjCullRegister(o);
        topdownA19ActorStep(o);
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
