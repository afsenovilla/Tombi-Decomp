// FUNC 800e8ebc 180 I0NFO3
// MATCHING 800e8ebc 180
#include "TOBJ.H"
extern void ObjFreeDup(TObj *o);
extern void ObjCullRegister(TObj *o);
extern unsigned char D_8009CE34, D_800A60A3;

/* Handler of an object that is there only until event 0x90 starts. */
void tunnelEvent90BlockHandler(TObj *o)
{
    switch (o->b04) {
    case 0:
        if (D_8009CE34 != 0) o->b04 = 3;
        else o->b04++;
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
