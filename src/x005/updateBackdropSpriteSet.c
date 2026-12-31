// FUNC 80115fe0 456 X005
// MATCHING 80115fe0 456
#include "spad.h"
#include "TOBJ.H"
extern void *A05_BACKDROP_SPRITE_SET_ANIMS[];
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
            o->b0d = 0x81;
            o->b.p.whole = 0x82;
            o->b0f = 0;
            o->w1e = 4;
            o->anim = A05_BACKDROP_SPRITE_SET_ANIMS[o->subtype];
            break;
        case 1:
            o->b0d = 1;
            o->b.p.whole = 0x82;
            o->b0f = 0;
            o->w1e = 4;
            o->anim = A05_BACKDROP_SPRITE_SET_ANIMS[o->subtype];
            break;
        case 2:
            o->b0d = 1;
            o->b0f = 1;
            o->b.p.whole = 0;
            o->w1e = 4;
            o->anim = A05_BACKDROP_SPRITE_SET_ANIMS[o->subtype];
            break;
        }
        o->d3c = SPAD.i2d4;
        FUN_8001fe6c(o);
        break;
    case 1:
        o->visible = 1;
        o->a.p.whole = o->d30 - (*(unsigned short*)((char*)&SPAD.i174 + 2));
        o->y.p.whole = o->d34 - ((unsigned short*)&SPAD.s186)[0];
        FUN_80018ca4(o);
        FUN_8001fec0(o);
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        FUN_800187e4(o);
        break;
    }
}
