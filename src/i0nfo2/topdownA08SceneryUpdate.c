// FUNC 800f1a3c 36 I0NFO2
// MATCHING 800f1a3c 36
#include "TOBJ.H"
extern void ObjListPush_1F800220(TObj *o);

/* Shows a scenery sprite of Baccus Lake, dark if it is in a room other than the one the player is in. */
void topdownA08SceneryUpdate(TObj *o)
{
    o->visible = 1;
    ObjListPush_1F800220(o);
}
