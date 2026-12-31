// FUNC 800f6cf8 100 I0NFO2
// MATCHING 800f6cf8 100
#include "TOBJ.H"
extern void func_80018CA4(TObj *o); /* ObjListPush_1F800220 */
extern unsigned char D_800A60A3;

/* Shows a scenery sprite of Lumberjack Town, dark if it is in a room other than the one the player is in. */
void topdownA11SceneryUpdate(TObj *o)
{
    if (D_800A60A3 != 0) {
        if (D_800A60A3 == *(unsigned char *)&o->wb6) o->b6b = 0x80;
        else o->b6b = 0;
    } else {
        if ((unsigned short)o->wb6 != 0) o->b6b = 0;
        else o->b6b = 0x80;
    }
    o->visible = 1;
    func_80018CA4(o);
}
