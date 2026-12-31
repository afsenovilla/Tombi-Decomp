// FUNC 800ede78 176 I0NFO3
// MATCHING 800ede78 176
#include "TOBJ.H"
extern void freeObjectLayer2(TObj *o);
extern void ObjCullRegister(TObj *o);
extern void tunnelActorStep(TObj *o);
extern void tunnelActorInit(TObj *o);

/* Handler of a character of the tunnels. */
void tunnelActorHandler(TObj *o)
{
    switch (o->b04) {
    case 0:
        tunnelActorInit(o);
        break;
    case 1:
        *(signed char *)&o->b0f = -4;
        ObjCullRegister(o);
        tunnelActorStep(o);
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
