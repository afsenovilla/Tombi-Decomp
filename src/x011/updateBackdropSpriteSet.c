// FUNC 8011617c 600 X011
// MATCHING 8011617c 600
#include "spad.h"
#include "TOBJ.H"
extern void *D_8011C2AC[];
extern void *D_8011C2B8[];
extern short FUN_8005e420(int, int); /* GetClut */
extern void FUN_8001fe6c(TObj *); /* AnimLoadDuration */
extern void FUN_8001fec0(TObj *); /* AnimAdvance */
extern void FUN_80018ca4(TObj *); /* ObjListPush_1F800220 */
extern void FUN_800187e4(TObj *); /* ObjFree */

/* Handler of a background sprite fixed to the camera. */
void updateBackdropSpriteSet(TObj *o)
{
    switch (o->b04) {
    case 0:
        o->b04++;
        o->animFrame = 1;
        o->w08 = FUN_8005e420(0x80, 0x1ff);
        o->b0a = 7;
        o->d30 = o->a.p.whole;
        o->d34 = o->y.p.whole;
        switch (o->subtype) {
        case 0:
            o->b0d = 1;
            o->w1e = 4;
            o->b.p.whole = 200;
            o->b0f = 2;
            o->anim = D_8011C2AC[o->b0c];
            break;
        case 1:
            o->b0d = 0x81;
            o->w1e = 4;
            o->b.p.whole = 100;
            o->b0f = 10;
            o->anim = D_8011C2AC[o->b0c];
            break;
        case 2:
            o->b0d = 1;
            o->w1e = 4;
            o->b.p.whole = 100;
            o->b0f = 0x32;
            o->anim = D_8011C2AC[o->b0c];
            break;
        case 3:
            o->b0d = 1;
            o->w1e = 4;
            o->b.p.whole = 100;
            *(signed char *)&o->b0f = -10;
            o->anim = D_8011C2B8[o->b0c];
            break;
        }
        o->d3c = SPAD.i2d4;
        FUN_8001fe6c(o);
        break;
    case 1:
        if (o->subtype != 1) {
            o->visible = 1;
            o->a.p.whole = o->d30 - (*(unsigned short*)((char*)&SPAD.i174 + 2));
            o->y.p.whole = o->d34 - ((unsigned short*)&SPAD.s186)[0];
            FUN_80018ca4(o);
            FUN_8001fec0(o);
        }
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        FUN_800187e4(o);
        break;
    }
}
