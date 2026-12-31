// FUNC 80117468 584 X006
// MATCHING 80117468 584
#include "spad.h"
#include "TOBJ.H"
extern char D_80122C38[];
extern char D_80122C40[];
extern char D_80122C48[];
extern char D_80122C7C[];
extern char D_80122CB0[];
extern char D_80122CE4[];
extern char D_80122CF4[];
static void *D_80122BF8[7] = {
    D_80122C38, D_80122C40, D_80122C48, D_80122C7C,
    D_80122CB0, D_80122CE4, D_80122CF4,
};
extern short GetClut(int, int);
extern void AnimLoadDuration(TObj *);
extern void AnimAdvance(TObj *);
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
        o->d30 = o->a.p.whole;
        o->d34 = o->y.p.whole;
        switch (o->subtype) {
        case 0:
            o->b0d = 1;
            o->w08 = GetClut(0x80, 0x1ff);
            o->w1e = 2;
            o->anim = D_80122BF8[o->b0c];
            break;
        case 1:
            o->b0d = 1;
            o->w08 = GetClut(0x80, 0x1ff);
            o->w1e = 4;
            o->anim = D_80122BF8[o->b0c];
            break;
        case 2:
            o->b0d = 1;
            o->w08 = GetClut(0x80, 0x1ff);
            o->w1e = 4;
            o->anim = D_80122BF8[o->b0c];
            break;
        case 3:
            o->b0d = 1;
            o->w08 = GetClut(0x80, 0x1ff);
            o->w1e = 4;
            o->anim = D_80122BF8[o->b0c];
            break;
        case 4:
            o->b0d = 1;
            o->w08 = GetClut(0x80, 0x1ff);
            o->w1e = 6;
            o->anim = D_80122BF8[o->b0c];
            break;
        case 5:
            o->b0d = 1;
            o->w08 = GetClut(0x90, 0x1e0);
            o->w1e = 8;
            o->anim = D_80122BF8[o->b0c];
            break;
        case 6:
            o->b0d = 1;
            o->w08 = GetClut(0x80, 0x1fe);
            o->w1e = 0x10;
            o->anim = D_80122BF8[o->b0c];
            break;
        }
        o->d3c = SPAD.i2d4;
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
