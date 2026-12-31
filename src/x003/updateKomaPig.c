// FUNC 80124b78 1156 X003
// MATCHING 80124b78 1156
// VERSION SLPS_01144 x03 801239E4 1156
// VERSION SCUS_94236 x03 80123EC8 1156
#include "camera.h"
#if defined(VERSION_SLPS_01144) || defined(VERSION_SCUS_94236)
// Japanese version of PAL x003 80124B78 (x003/func_80124B78.c): 160 -> 152.
#include "spad.h"
#include "gvars.h"
#include "TOBJ.H"
typedef void (*Fn)(TObj *);
#define WD2(o) (*(short *)((char *)(o) + 0xd2))
typedef struct { unsigned char b0, b1; } X;
extern Fn D_80135C64[];
extern int isObjectInView(TObj *);
extern int FUN_800202b4(TObj *);
extern int FUN_8001f9e0(void);
extern void freeObjectLayer2(TObj *);
extern void func_801226A0(TObj *);
extern void func_80121FD0(TObj *);
extern void func_80121A88(TObj *);
extern void func_80121398(TObj *);
extern void func_801210A8(TObj *);
extern void func_801209F8(TObj *);
extern void func_8012338C(TObj *);
extern void func_80122DB4(TObj *);
extern void func_80122C44(TObj *);

/* Handler of the Koma pig in area 0: start by variant, normal states, hit, held and thrown. */
void func_80124B78(TObj *o)
{
    X *x = (X *)((char *)o + 0xb4);

    switch (o->b04) {
    case 0:
        switch (o->step) {
        case 0:
            o->box0 = 10;
            o->box1 = 0x14;
            o->box2 = 0x10;
            o->box3 = 0x20;
            o->animFrame &= 1;
            if (o->animFrame)
                o->wb8 = -0x10;
            else
                o->wb8 = 0x10;
            o->d3c = SPAD.i2d0;
            o->w1e = 1;
            o->b0a = 2;
            o->b0d = 0;
            o->b69 = 0;
            o->b68 = 0;
            *(signed char *)&o->b0f = -9;
            x->b1 = 0;
            o->anim = 0;
            o->d8c = 0;
            o->w98 = 3;
            o->step++;
            break;
        case 1:
            if (isObjectInView(o)) {
                o->step = 0;
                o->b04++;
            }
            break;
        }
        break;
    case 1:
        if (GVARS.b42 != 0 && o->subtype != 4) {
            FUN_800202b4(o);
            break;
        }
        if (o->b9e == 0) {
            switch (o->step) {
            case 0:
                if (FUN_800202b4(o) == 0)
                    break;
                D_80135C64[o->subtype](o);
                goto chk;
            case 1:
                if (FUN_800202b4(o) == 0)
                    break;
                switch (o->state) {
                case 0:
                    func_801226A0(o);
                    break;
                case 1:
                case 2:
                    func_80121FD0(o);
                    break;
                case 3:
                    func_80121A88(o);
                    break;
                case 4:
                    func_80121398(o);
                    break;
                case 5:
                case 6:
                    func_801210A8(o);
                    break;
                case 7:
                    func_801209F8(o);
                    break;
                case 8:
                case 9:
                    break;
                }
            chk:
                if (o->w98 == 0) {
                    o->active = 2;
                    o->b04 = 2;
                    o->step = 2;
                    o->state = 0;
                }
                break;
            }
            if (((SPAD.s1f8 + SPAD.i198) & 0xf) == 0 && CAMERA_SCROLL.maxY + 0x98 < o->y.p.whole)
                o->b04 = 3;
        } else {
            FUN_800202b4(o);
            if (o->b9f == 0) {
                WD2(o) = o->h->p.whole;
                o->b9f = 0xf;
            } else {
                o->h->p.whole = (short)(WD2(o) - 2) + (FUN_8001f9e0() & 3);
                if (--o->b9f == 0) {
                    o->b9e = 0;
                    o->h->p.whole = WD2(o);
                }
            }
        }
        o->b9d = 0;
        break;
    case 2:
        switch (o->step) {
        case 0:
            if (GVARS.b42 != 0) {
                FUN_800202b4(o);
                break;
            }
            func_8012338C(o);
            FUN_800202b4(o);
            if (o->w98 == 0) {
                o->active = 2;
                o->b04 = 2;
                o->step = 2;
                o->state = 0;
            }
            if (((SPAD.s1f8 + SPAD.i198) & 0xf) == 0 && CAMERA_SCROLL.maxY + 0x98 < o->y.p.whole)
                o->b04 = 3;
            break;
        case 1:
            func_80122DB4(o);
            FUN_800202b4(o);
            break;
        case 2:
            func_80122C44(o);
            if (FUN_800202b4(o) == 0)
                o->b04 = 3;
            break;
        }
        break;
    case 3:
        if (o->subtype >= 2) {
            (*(short *)o->d90)--;
            freeObjectLayer2(o);
        } else {
            freeObjectLayer2(o);
        }
        break;
    }
}
#else
#include "spad.h"
#include "gvars.h"
#include "TOBJ.H"
typedef void (*Fn)(TObj *);
#define WD2(o) (*(short *)((char *)(o) + 0xd2))
typedef struct { unsigned char b0, b1; } X;
extern void komaPigStandPose();
extern void komaPigWaitForPlayer();
extern void komaPigSceneEntry();
extern void komaPigWaitForPlayerB();
extern void komaPigDropInIntro();
static Fn D_80135C64[5] = {
    (Fn)komaPigStandPose, (Fn)komaPigWaitForPlayer, (Fn)komaPigSceneEntry, (Fn)komaPigWaitForPlayerB,
    (Fn)komaPigDropInIntro,
};
extern int isObjectInView(TObj *);
extern int FUN_800202b4(TObj *);
extern int FUN_8001f9e0(void);
extern void freeObjectLayer2(TObj *);
extern void komaPigIdle(TObj *);
extern void komaPigWalk(TObj *);
extern void komaPigRest(TObj *);
extern void komaPigLeap(TObj *);
extern void komaPigJump(TObj *);
extern void komaPigFall(TObj *);
extern void komaPigHit(TObj *);
extern void komaPigGrabbed(TObj *);
extern void komaPigDefeated(TObj *);

/* Handler of the Koma pig in area 0: start by variant, normal states, hit, held and thrown. */
void updateKomaPig(TObj *o)
{
    X *x = (X *)((char *)o + 0xb4);

    switch (o->b04) {
    case 0:
        switch (o->step) {
        case 0:
            o->box0 = 10;
            o->box1 = 0x14;
            o->box2 = 0x10;
            o->box3 = 0x20;
            o->animFrame &= 1;
            if (o->animFrame)
                o->wb8 = -0x10;
            else
                o->wb8 = 0x10;
            o->d3c = SPAD.i2d0;
            o->w1e = 1;
            o->b0a = 2;
            o->b0d = 0;
            o->b69 = 0;
            o->b68 = 0;
            *(signed char *)&o->b0f = -9;
            x->b1 = 0;
            o->anim = 0;
            o->d8c = 0;
            o->w98 = 3;
            o->step++;
            break;
        case 1:
            if (isObjectInView(o)) {
                o->step = 0;
                o->b04++;
            }
            break;
        }
        break;
    case 1:
        if (GVARS.b42 != 0 && o->subtype != 4) {
            FUN_800202b4(o);
            break;
        }
        if (o->b9e == 0) {
            switch (o->step) {
            case 0:
                if (FUN_800202b4(o) == 0)
                    break;
                D_80135C64[o->subtype](o);
                goto chk;
            case 1:
                if (FUN_800202b4(o) == 0)
                    break;
                switch (o->state) {
                case 0:
                    komaPigIdle(o);
                    break;
                case 1:
                case 2:
                    komaPigWalk(o);
                    break;
                case 3:
                    komaPigRest(o);
                    break;
                case 4:
                    komaPigLeap(o);
                    break;
                case 5:
                case 6:
                    komaPigJump(o);
                    break;
                case 7:
                    komaPigFall(o);
                    break;
                case 8:
                case 9:
                    break;
                }
            chk:
                if (o->w98 == 0) {
                    o->active = 2;
                    o->b04 = 2;
                    o->step = 2;
                    o->state = 0;
                }
                break;
            }
            if (((SPAD.s1f8 + SPAD.i198) & 0xf) == 0 && CAMERA_SCROLL.maxY + 0xa0 < o->y.p.whole)
                o->b04 = 3;
        } else {
            FUN_800202b4(o);
            if (o->b9f == 0) {
                WD2(o) = o->h->p.whole;
                o->b9f = 0xf;
            } else {
                o->h->p.whole = (short)(WD2(o) - 2) + (FUN_8001f9e0() & 3);
                if (--o->b9f == 0) {
                    o->b9e = 0;
                    o->h->p.whole = WD2(o);
                }
            }
        }
        o->b9d = 0;
        break;
    case 2:
        switch (o->step) {
        case 0:
            if (GVARS.b42 != 0) {
                FUN_800202b4(o);
                break;
            }
            komaPigHit(o);
            FUN_800202b4(o);
            if (o->w98 == 0) {
                o->active = 2;
                o->b04 = 2;
                o->step = 2;
                o->state = 0;
            }
            if (((SPAD.s1f8 + SPAD.i198) & 0xf) == 0 && CAMERA_SCROLL.maxY + 0xa0 < o->y.p.whole)
                o->b04 = 3;
            break;
        case 1:
            komaPigGrabbed(o);
            FUN_800202b4(o);
            break;
        case 2:
            komaPigDefeated(o);
            if (FUN_800202b4(o) == 0)
                o->b04 = 3;
            break;
        }
        break;
    case 3:
        if (o->subtype >= 2) {
            (*(short *)o->d90)--;
            freeObjectLayer2(o);
        } else {
            freeObjectLayer2(o);
        }
        break;
    }
}
#endif
