// FUNC 800f1500 144 I0NFO2
// MATCHING 800f1500 144
#include "TOBJ.H"
extern void ObjListPush_1F800220(TObj *o);
extern void AnimAdvance(TObj *o);
extern unsigned char D_800A60A3;

/* Shows a scenery sprite of the Hidden Village, dark if it is in a room other than the one the player is
 * in. */
void topdownA19SceneryUpdate(TObj *o)
{
    if (D_800A60A3 != 0) {
        if (D_800A60A3 == *(unsigned char *)&o->wb6) o->b6b = 0x80;
        else o->b6b = 0;
    } else {
        if ((unsigned short)o->wb6 != 0) o->b6b = 0;
        else o->b6b = 0x80;
    }
    AnimAdvance(o);
    o->visible = 1;
    ObjListPush_1F800220(o);
    o->visible = 1;
    ObjListPush_1F800220(o);
}
