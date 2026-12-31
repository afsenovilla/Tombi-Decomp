// FUNC 8011ae9c 268 X004
// MATCHING 8011ae9c 268
#include "spad.h"
#include "TOBJ.H"

extern void *D_80134D60[];
extern int ObjCullRegister(TObj *);
extern void ObjFree(TObj *);

/* Handler of a stone tablet with a key and of its golden pieces. Their exact use is not certain. */
void updateKeyTablet(TObj *o)
{
    switch (o->b04) {
    case 0:
        o->b04++;
        o->w1e = 9;
        o->b0d = 0;
        o->d3c = ((int*)&SPAD.i2d4)[0];
        if (o->subtype == 0) {
            o->anim = D_80134D60[0];
        } else {
            o->anim = D_80134D60[o->subtype];
        }
        break;
    case 1:
        ObjCullRegister(o);
        if (o->subtype != 0) {
            switch (o->step) {
            case 0:
                o->timer = 0x1a;
                break;
            case 1:
                break;
            case 2:
                break;
            }
        }
        break;
    case 2:
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
