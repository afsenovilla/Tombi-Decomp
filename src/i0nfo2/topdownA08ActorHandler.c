// FUNC 800f18c0 168 I0NFO2
// MATCHING 800f18c0 168
#include "TOBJ.H"
extern void freeObjectLayer2(TObj *o);
extern void ObjCullRegister(TObj *o);
extern void AnimAdvance(TObj *o);
extern void topdownA08ActorInit(TObj *o);

/* Handler of a character of Baccus Lake, seen from above. */
void topdownA08ActorHandler(TObj *o)
{
    switch (o->b04) {
    case 0:
        topdownA08ActorInit(o);
        break;
    case 1:
        ObjCullRegister(o);
        AnimAdvance(o);
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
