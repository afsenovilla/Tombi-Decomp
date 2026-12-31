// FUNC 80118c1c 396 X001
// MATCHING 80118c1c 396
#include "spad.h"
#include "TOBJ.H"
extern short SCENERY_SPRITE_CLUT_Y[];
extern short SCENERY_SPRITE_CLUT_X[];
extern char D_8013E788[];
extern char D_8013E78C[];
extern char D_8013E790[];
extern char D_8013E760[];
extern char D_8013E764[];
extern char D_8013E768[];
extern char D_8013E76C[];
extern char D_8013E770[];
extern char D_8013E774[];
extern char D_8013E778[];
extern char D_8013E77C[];
extern char D_8013E780[];
extern char D_8013E784[];
static void **D_8013C3C4[16] = {
    (void **)D_8013E788, (void **)D_8013E78C, (void **)D_8013E790, 0,
    0, 0, (void **)D_8013E760, (void **)D_8013E764,
    (void **)D_8013E768, (void **)D_8013E76C, (void **)D_8013E770, (void **)D_8013E774,
    (void **)D_8013E778, (void **)D_8013E77C, (void **)D_8013E780, (void **)D_8013E784,
};
extern short FUN_8005e420(int, int); /* GetClut */
extern int cullObjectToDrawList(TObj *, int);
extern void ObjFree(TObj *);

/* Handler of a scenery sprite, with its scale and rotation. */
void updateScenerySprite(TObj *o)
{
    unsigned char v;

    switch (o->b04) {
    case 0:
        o->w1e = 9;
        o->b0d = 0;
        if (SCENERY_SPRITE_CLUT_Y[o->subtype]) {
            o->b0d = 1;
            o->w08 = FUN_8005e420(SCENERY_SPRITE_CLUT_X[o->subtype], SCENERY_SPRITE_CLUT_Y[o->subtype] + o->b0c);
        }
        o->d3c = ((int*)&SPAD.i2d4)[0];
        o->anim = *D_8013C3C4[o->subtype];
        o->b04++;
        v = *(unsigned char *)&o->box0 >> 4;
        if (v < 12)
            o->d64 = (v << 10) + 0x1000;
        else
            o->d64 = 0x1000 - ((v - 11) << 9);
        v = *(unsigned char *)&o->box0 & 0xf;
        if (v < 8)
            o->d8c = v << 2;
        else
            o->d8c = (unsigned char)(-((int)(v - 7) << 5) / 8);
        break;
    case 1:
        cullObjectToDrawList(o, 0xf0);
        break;
    case 2:
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
