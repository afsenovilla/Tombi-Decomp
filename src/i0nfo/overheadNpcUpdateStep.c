// FUNC 800e8398 136 I0NFO
// MATCHING 800e8398 136
#include "TOBJ.H"
extern void cullObjectToDrawList(TObj *o, int a);
extern void ObjCullRegister(TObj *o);
extern void AnimAdvance(TObj *o);

/* Animates a simple character while it is on screen. */
void overheadNpcUpdateStep(TObj *o)
{
    switch (o->step) {
    case 0:
        if (o->b0c == 0x23) {
            cullObjectToDrawList(o, 0x6C);
        } else {
    case 1: case 2: case 3: case 4: case 5:
            ObjCullRegister(o);
        }
        if (o->visible != 0) {
            AnimAdvance(o);
        }
        break;
    case 6:
        break;
    }
}
