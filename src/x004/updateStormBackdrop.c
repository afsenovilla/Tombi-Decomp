// FUNC 8011d544 704 X004
// MATCHING 8011d544 704
// VERSION SLPS_01144 x04 8011C14C 692
#if defined(VERSION_SLPS_01144)
#include "camera.h"
#include "spad.h"
#include "gvars.h"
#include "TOBJ.H"
#include "gamestate.h"
extern char D_801350C0[];
extern char D_801350C8[];
extern char D_801350D0[];
extern char D_801350D8[];
static void *D_80134D50[4] = {
    D_801350C0, D_801350C8, D_801350D0, D_801350D8,
};
extern void stormBackdropCycleClut(TObj *);
extern void drawScreenFade(short);
extern void playSFX(int);
extern void ObjListPush_1F80022C(TObj *);
extern void freeObjectLayer7(TObj *);

/* Places the object for the current camera position. */
static __inline__ void place(TObj *o)
{
    int x;
    short a;
    short y;

    {
        int d = o->d30;
        x = ((unsigned int)((d - (*(unsigned short*)((char*)&SPAD.i174 + 2)) + ((CAMERA_SCROLL.rotY >> 8) << 4)) << 21)) >> 23;
    }
    a = x;
    if (x >= 0x180 && x <= 0x1c0) {
        return;
    }
    if (x > 0x1c0) {
        a = -(unsigned char)(~x + 1);
    }
    {
        unsigned short s = SPAD.s186;
        int g = CAMERA_SCROLL.rotX;
        y = (short)(o->d34 - s - ((g >> 8) << 4)) >> 2;
    }
    *(short *)((char *)o + 0x12) = a;
    o->b.p.whole = 0;
    o->visible = 1;
    o->y.p.whole = y;
    ObjListPush_1F80022C(o);
}

/* Handler of the stormy sky of the mansion, with its lightning and thunder. */
void func_8011C14C(TObj *o)
{
    unsigned char t;
    int pa;
    int dd;
    int c;
    int k;

    t = o->b04;
    switch (t) {
    case 0:
        k = o->b0c;
        pa = o->a.p.whole;
        o->w1e = 10;
        o->b0d = 0;
        o->anim = D_80134D50[k];
        dd = ((int*)&SPAD.i2d4)[0];
        o->d30 = pa;
        o->d34 = o->y.p.whole;
        o->b6b = 0;
        o->animFrame = 0;
        o->timer = 0xe8;
        o->b04++;
        o->w22 = 0x3c;
        o->d3c = dd;
        break;
    case 1:
        if (!(GAME.purifiedAreas & 8) && o->subtype) {
            stormBackdropCycleClut(o);
            switch (o->step) {
            case 0:
                if (GAME.fadeScreenControl == 0) {
                    GVARS.fadeEffect = 1;
                    o->animTimer = 0x17c;
                    o->animFrame = 0x80;
                    o->step++;
                }
                break;
            case 1:
                drawScreenFade(o->animFrame);
                o->animFrame = (o->animFrame - 0x10) & 0xff;
                if (o->animFrame == 0) {
                    playSFX(0x82);
                    o->animTimer = 0x17c;
                    o->step++;
                }
                if (GAME.fadeScreenControl == 3) {
                    o->step = 3;
                }
                break;
            case 2:
                c = o->animTimer;
                o->animTimer = c - 1;
                if (c == 0) {
                    o->animFrame = 0x80;
                    o->step--;
                }
                if (GAME.fadeScreenControl == 3) {
                    o->step = 3;
                }
                break;
            }
        }
        place(o);
        break;
    case 2:
        o->b04 = t + 1;
        break;
    case 3:
        freeObjectLayer7(o);
        break;
    }
}
#else
#include "camera.h"
#include "spad.h"
#include "gvars.h"
#include "TOBJ.H"
#include "gamestate.h"
extern char D_801350C0[];
extern char D_801350C8[];
extern char D_801350D0[];
extern char D_801350D8[];
static void *D_80134D50[4] = {
    D_801350C0, D_801350C8, D_801350D0, D_801350D8,
};
extern void stormBackdropCycleClut(TObj *);
extern void drawScreenFade(short);
extern void playSFX(int);
extern void ObjListPush_1F80022C(TObj *);
extern void freeObjectLayer7(TObj *);

/* Places the object for the current camera position. */
static __inline__ void place(TObj *o)
{
    int x;
    short a;
    short y;

    {
        int d = o->d30;
        x = ((unsigned int)((d - (*(unsigned short*)((char*)&SPAD.i174 + 2)) + ((CAMERA_SCROLL.rotY >> 8) << 4)) << 21)) >> 23;
    }
    a = x;
    if (x >= 0x180 && x <= 0x1c0) {
        return;
    }
    if (x > 0x1c0) {
        a = -(unsigned char)(~x + 1);
    }
    {
        unsigned short s = SPAD.s186;
        int g = CAMERA_SCROLL.rotX;
        y = (short)(o->d34 - s - ((g >> 8) << 3)) >> 2;
    }
    *(short *)((char *)o + 0x12) = a;
    o->b.p.whole = 0;
    o->visible = 1;
    o->y.p.whole = y;
    ObjListPush_1F80022C(o);
}

/* Handler of the stormy sky of the mansion, with its lightning and thunder. */
void updateStormBackdrop(TObj *o)
{
    unsigned char t;
    int pa;
    int dd;
    int c;

    t = o->b04;
    switch (t) {
    case 0:
        o->b0d = 0;
        o->w1e = 10;
        o->y.p.whole += 0x40;
        o->anim = D_80134D50[o->b0c];
        dd = ((int*)&SPAD.i2d4)[0];
        pa = o->a.p.whole;
        o->d30 = pa;
        o->d34 = o->y.p.whole;
        o->b6b = 0;
        o->animFrame = 0;
        o->timer = 0xe8;
        o->b04++;
        o->w22 = 0x3c;
        o->d3c = dd;
        break;
    case 1:
        if (!(GAME.purifiedAreas & 8) && o->subtype) {
            stormBackdropCycleClut(o);
            switch (o->step) {
            case 0:
                if (GAME.fadeScreenControl == 0) {
                    GVARS.fadeEffect = 1;
                    o->animTimer = 0x17c;
                    o->animFrame = 0x80;
                    o->step++;
                }
                break;
            case 1:
                drawScreenFade(o->animFrame);
                o->animFrame = (o->animFrame - 0x10) & 0xff;
                if (o->animFrame == 0) {
                    playSFX(0x82);
                    o->animTimer = 0x17c;
                    o->step++;
                }
                if (GAME.fadeScreenControl == 3) {
                    o->step = 3;
                }
                break;
            case 2:
                c = o->animTimer;
                o->animTimer = c - 1;
                if (c == 0) {
                    o->animFrame = 0x80;
                    o->step--;
                }
                if (GAME.fadeScreenControl == 3) {
                    o->step = 3;
                }
                break;
            }
        }
        place(o);
        break;
    case 2:
        o->b04 = t + 1;
        break;
    case 3:
        freeObjectLayer7(o);
        break;
    }
}
#endif
