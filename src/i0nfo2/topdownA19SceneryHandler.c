// FUNC 800f1590 268 I0NFO2
// MATCHING 800f1590 268
#include "TOBJ.H"
extern void ObjFree(TObj *o);
extern void ObjListPush_1F800220(TObj *o);
extern void AnimAdvance(TObj *o);
extern void topdownA19SceneryInit(TObj *o);
extern unsigned char D_800A60A3;

/* Handler of a scenery sprite of the Hidden Village. */
void topdownA19SceneryHandler(TObj *o)
{
    switch (o->b04) {
    case 0:
        topdownA19SceneryInit(o);
        break;
    case 1:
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
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
