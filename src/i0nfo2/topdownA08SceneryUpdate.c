// FUNC 800f1a3c 36 I0NFO2
// MATCHING 800f1a3c 36
#include "TOBJ.H"
extern void func_80018CA4(TObj *o); /* ObjListPush_1F800220 */

/* Shows a scenery sprite of Baccus Lake, dark if it is in a room other than the one the player is in. */
void topdownA08SceneryUpdate(TObj *o)
{
    o->visible = 1;
    func_80018CA4(o);
}
