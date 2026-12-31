// FUNC 800f05b0 168 I0NFO2
// MATCHING 800f05b0 168
#include "TOBJ.H"
extern void freeObjectLayer2(TObj *o);
extern void ObjCullRegister(TObj *o);
extern void topdownActorStep(TObj *o);
extern void topdownActorInit(TObj *o);

/* Handler of a character of the towns seen from above, seen from above. */
void topdownActorHandler(TObj *o)
{
    switch (o->b04) {
    case 0:
        topdownActorInit(o);
        break;
    case 1:
        ObjCullRegister(o);
        topdownActorStep(o);
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
