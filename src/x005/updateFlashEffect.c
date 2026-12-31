// FUNC 800eb394 376 X005
// MATCHING 800eb394 376
#include "TOBJ.H"
extern void ObjCullRegister(TObj *);
extern int AnimAdvance(TObj *);
extern void SfxPlay2(int, int);
extern void ObjFree(TObj *);

/* Handler of a large flash of light, by its kind. */
void updateFlashEffect(TObj *o)
{
    switch (o->b04) {
    case 0:
        o->b04++;
        break;
    case 1:
        ObjCullRegister(o);
        if (o->visible) {
            switch (o->subtype) {
            case 0:
                switch (o->state) {
                case 0:
                    o->state++;
                    break;
                case 1:
                    AnimAdvance(o);
                    break;
                }
                break;
            case 1:
                switch (o->state) {
                case 0:
                    SfxPlay2(0xe, 4);
                    o->state++;
                    break;
                case 1:
                    if (AnimAdvance(o))
                        o->b04 = 2;
                    break;
                }
                break;
            case 2:
                switch (o->state) {
                case 0:
                    SfxPlay2(0xe, 0);
                    o->state++;
                    break;
                case 1:
                    if (AnimAdvance(o))
                        o->b04 = 2;
                    break;
                }
                break;
            }
        }
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
