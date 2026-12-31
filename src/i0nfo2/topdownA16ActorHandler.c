// FUNC 800f3d84 168 I0NFO2
// MATCHING 800f3d84 168
#include "TOBJ.H"
extern void func_80018790(TObj *o); /* freeObjectLayer2 */
extern void func_800202B4(TObj *o); /* ObjCullRegister */
extern void topdownA16ActorStep(TObj *o);
extern void topdownA16ActorInit(TObj *o);

/* Handler of a character of Stonetown, seen from above. */
void topdownA16ActorHandler(TObj *o)
{
    switch (o->b04) {
    case 0:
        topdownA16ActorInit(o);
        break;
    case 1:
        func_800202B4(o);
        topdownA16ActorStep(o);
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        func_80018790(o);
        break;
    }
}
