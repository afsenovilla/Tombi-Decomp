// FUNC 801167bc 364 X002
// MATCHING 801167bc 364
#include "spad.h"
#include "TOBJ.H"

extern void *D_1F8002D4[];
extern void *A02_BACKDROP_SPRITE_ANIMS[];
extern short GetClut(int, int);
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern void ObjListPush_1F800220(TObj *);
extern void ObjFree(TObj *);

/* Handler of a sprite of the far background. */
void updateBackdropSprite(TObj *o)
{
    switch (o->b04) {
    case 0:
        o->b04++;
        o->animFrame = 1;
        o->b0a = 7;
        o->b0d = 1;
        o->d30 = o->a.p.whole;
        o->d34 = o->y.p.whole;
        if (o->subtype == 0) {
            o->w08 = GetClut(0x80, 0x1ff);
            o->w1e = 4;
        } else {
            o->w08 = GetClut(0x130, 0x1e0);
            o->w1e = 6;
        }
        o->anim = A02_BACKDROP_SPRITE_ANIMS[o->b0c];
        o->d3c = (int)D_1F8002D4[0];
        AnimLoadDuration(o);
        break;
    case 1:
        o->a.p.whole = o->d30 - (*(unsigned short*)((char*)&SPAD.i174 + 2));
        o->y.p.whole = o->d34 - ((unsigned short*)&SPAD.s186)[0];
        o->visible = 1;
        ObjListPush_1F800220(o);
        AnimAdvance(o);
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
