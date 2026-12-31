// FUNC 800e8f70 156 I0NFO3
// MATCHING 800e8f70 156
#include "TOBJ.H"
extern void ObjFreeDup(TObj *o);
extern void ObjCullRegister(TObj *o);
extern unsigned char D_800A60A3;

/* Handler of an object that does not move. */
void tunnelStaticObjHandler(TObj *o)
{
    switch (o->b04) {
    case 0:
        o->b04++;
        o->active = 2;
        break;
    case 1:
        if (D_800A60A3 == 0) ObjCullRegister(o);
        break;
    case 2:
        break;
    case 3:
        ObjFreeDup(o);
        break;
    }
}
