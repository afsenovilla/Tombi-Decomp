// FUNC 801162d0 572 X016
// MATCHING 801162d0 572
#include "spad.h"
#include "gcd.h"
#include "TOBJ.H"

extern void *D_8011B404[], *D_8011B410[];
extern char D_8011B468[];
extern char D_8011B470[];
extern char D_8011B478[];
extern char D_8011B480[];
static void *D_8011B3F4[4] = {
    D_8011B468, D_8011B470, D_8011B478, D_8011B480,
};
extern int DAT_1f8002d4;
extern short GetClut(int, int);
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern void ObjListPush_1F800220(TObj *);
extern void ObjFree(TObj *);

/* Handler of a background sprite fixed to the camera. */
void updateBackdropSpriteSet(TObj *o)
{
    switch (o->b04) {
    case 0:
        o->b04++;
        o->animFrame = 1;
        o->w08 = GetClut(0x80, 0x1ff);
        o->b0a = 7;
        o->d30 = o->a.p.whole;
        o->d34 = o->y.p.whole;
        switch (o->subtype) {
        case 0:
        case 1:
            o->b0d = 1;
            o->w1e = 4;
            o->b0f = 2;
            o->anim = D_8011B3F4[o->b0c];
            break;
        case 2:
            o->b0d = 1;
            o->w1e = 4;
            o->b0f = 2;
            o->b.p.whole = 200;
            o->anim = D_8011B3F4[o->b0c];
            break;
        case 3:
            o->b0d = 1;
            o->w1e = 4;
            o->b0f = 2;
            o->anim = D_8011B404[o->b0c];
            break;
        case 4:
            o->b0d = 1;
            o->w1e = 4;
            o->b0f = 2;
            o->anim = D_8011B410[o->b0c];
            break;
        }
        o->d3c = DAT_1f8002d4;
        AnimLoadDuration(o);
        break;
    case 1:
        if (o->subtype != 2 || GCD.bce05 == 0xff) {
            o->visible = 1;
            o->a.p.whole = o->d30 - ((unsigned short*)((char*)&SPAD.i174 + 2))[0];
            o->y.p.whole = o->d34 - ((unsigned short*)&SPAD.s186)[0];
            ObjListPush_1F800220(o);
            AnimAdvance(o);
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
