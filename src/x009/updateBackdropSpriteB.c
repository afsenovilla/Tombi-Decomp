// FUNC 80119bac 384 X009
// MATCHING 80119bac 384
#include "spad.h"
#include "TOBJ.H"
typedef struct { unsigned char b0f; char p; unsigned short w1e; unsigned short cx, cy; void **anims; } E12;
extern E12 D_8012ABBC[];
extern short SCREEN_ORIGIN_Y[];
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern void ObjFree(TObj *);
extern void ObjListPush_1F800220(TObj *);
extern unsigned short GetClut(int, int);

/* Handler of a background sprite that moves with the camera at its own speed. */
void updateBackdropSpriteB(TObj *o)
{
    E12 *e;
    unsigned char s = o->b04;

    switch (s) {
    case 0:
        o->b04 = s + 1;
        o->animFrame = 1;
        o->b0d = 1;
        o->b0a = 7;
        o->d30 = o->a.p.whole;
        o->d34 = o->y.p.whole;
        e = &D_8012ABBC[o->subtype];
        o->w1e = e->w1e;
        o->w08 = GetClut(e->cx, e->cy);
        o->b0f = e->b0f;
        o->anim = e->anims[o->b0c];
        o->d3c = ((int*)&SPAD.i2d4)[0];
        AnimLoadDuration(o);
        break;
    case 1:
        o->visible = 1;
        o->a.p.whole = o->d30 - ((short*)((char*)&SPAD.i174 + 2))[0];
        o->y.p.whole = o->d34 - SCREEN_ORIGIN_Y[0];
        ObjListPush_1F800220(o);
        AnimAdvance(o);
        break;
    case 2:
        o->b04 = s + 1;
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
