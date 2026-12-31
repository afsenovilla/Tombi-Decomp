// FUNC 8011afd8 544 X010
// MATCHING 8011afd8 544
#include "camera.h"
#include "spad.h"
#include "TOBJ.H"
#include "gamestate.h"

extern void *D_80131CAC;
extern char D_80131F54[];
extern char D_80131F5C[];
extern char D_80131F64[];
extern char D_80131F74[];
extern char D_80131F7C[];
extern char D_80131F84[];
extern char D_80131F8C[];
extern char D_80131F94[];
extern char D_80131F6C[];
static void *D_80131C64[9] = {
    D_80131F54, D_80131F5C, D_80131F64, D_80131F74,
    D_80131F7C, D_80131F84, D_80131F8C, D_80131F94,
    D_80131F6C,
};
extern void FUN_8001fe6c(TObj *); /* AnimLoadDuration */
extern void AnimAdvance(TObj *);
extern void ObjListPush_1F80022C(TObj *);
extern void freeObjectLayer7(TObj *);

/* Handler of a background sprite that moves slower than the camera, by its depth. */
void updateParallaxBackdropSprite(TObj *o)
{
    unsigned char t;
    int x, y;
    int a, b;

    t = o->b04;
    switch (t) {
    case 0:
        o->y.p.whole += 0x20;
        o->b0d = 0;
        if (o->subtype == 99) {
            if (GAME.purifiedAreas & 0x40) {
                o->b04 = 3;
                break;
            }
            o->b0f = 0;
            o->anim = D_80131CAC;
            o->w1e = 12;
            FUN_8001fe6c(o);
        } else {
            o->w1e = 13;
            o->anim = D_80131C64[o->subtype];
            o->b0f = 3;
        }
        o->d3c = ((int*)&SPAD.i2d4)[0];
        o->d30 = o->a.p.whole;
        o->d34 = o->y.p.whole;
        o->b04++;
        break;
    case 1:
        if (o->subtype == 99) AnimAdvance(o);
        a = o->d30;
        x = a - ((unsigned short*)((char*)&SPAD.i174 + 2))[0] + ((CAMERA_SCROLL.rotY >> 8) << 2);
        b = o->d34;
        y = b - ((unsigned short*)&SPAD.s186)[0] - ((CAMERA_SCROLL.rotX >> 8) << 3);
        switch (GAME.selectedSection) {
        case 0: case 2: case 4: case 6:
            x = (short)x >> 2;
            y = (short)y >> 1;
            break;
        case 1: case 5:
            x = (short)x >> 1;
            y = (short)y >> 1;
            break;
        }
        o->a.p.whole = x;
        o->y.p.whole = y;
        o->b.p.whole = 0;
        if (o->a.p.whole - 0x40 < 0x141 && o->a.p.whole + 0x40 >= 0) {
            o->visible = 1;
            ObjListPush_1F80022C(o);
        }
        break;
    case 2:
        o->b04 = t + 1;
        break;
    case 3:
        freeObjectLayer7(o);
        break;
    }
}
