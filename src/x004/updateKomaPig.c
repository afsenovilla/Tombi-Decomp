// FUNC 80123750 1092 X004
// MATCHING 80123750 1092
// VERSION SLPS_01144 x04 801221A8 1092
// VERSION SCUS_94236 x04 80122A00 1092
#include "camera.h"
#if defined(VERSION_SLPS_01144) || defined(VERSION_SCUS_94236)
// Japanese version of PAL x004 80123750 (x004/updateKomaPig.c): 160 -> 152.
#include "spad.h"
#include "gvars.h"
#include "TOBJ.H"
typedef void (*Fn)(TObj *);
#define WD2(o) (*(short *)((char *)(o) + 0xd2))
typedef struct { unsigned char b0, b1; } X;
extern Fn D_801310EC[];
extern int isObjectInView(TObj *);
extern int ObjCullRegister(TObj *);
extern int Rand(void);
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
        if (GVARS.b42 != 0) {
            ObjCullRegister(o);
            break;
        }
        if (o->b9e == 0) {
            switch (o->step) {
            case 0:
                if (ObjCullRegister(o) == 0)
                    break;
                D_801310EC[o->subtype](o);
                goto chk;
            case 1:
                if (ObjCullRegister(o) == 0)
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
            if (((SPAD.s1f8 + SPAD.i198) & 0xf) == 0 && CAMERA_SCROLL.maxY + 0x98 < o->y.p.whole)
                o->b04 = 3;
        } else {
            ObjCullRegister(o);
            if (o->b9f == 0) {
                WD2(o) = o->h->p.whole;
                o->b9f = 0xf;
            } else {
                o->h->p.whole = (short)(WD2(o) - 2) + (Rand() & 3);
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
                ObjCullRegister(o);
                break;
            }
            komaPigHit(o);
            ObjCullRegister(o);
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
            komaPigGrabbed(o);
            ObjCullRegister(o);
            break;
        case 2:
            komaPigDefeated(o);
            if (ObjCullRegister(o) == 0)
                o->b04 = 3;
            break;
        }
        break;
    case 3:
        freeObjectLayer2(o);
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
extern void komaPigSubtype0Step();
extern void komaPigSubtype1Step();
extern void komaPigSubtype2Step();
extern void bitingPlantSway();
extern void bitingPlantLunge();
extern void area4Type07StepCChain();
extern void area4Type07StepDChain();
static Fn D_801310EC[7] = {
    (Fn)komaPigSubtype0Step, (Fn)komaPigSubtype1Step, (Fn)komaPigSubtype2Step, (Fn)bitingPlantSway,
    (Fn)bitingPlantLunge, (Fn)area4Type07StepCChain, (Fn)area4Type07StepDChain,
};
extern int isObjectInView(TObj *);
extern int ObjCullRegister(TObj *);
extern int Rand(void);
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
        if (GVARS.b42 != 0) {
            ObjCullRegister(o);
            break;
        }
        if (o->b9e == 0) {
            switch (o->step) {
            case 0:
                if (ObjCullRegister(o) == 0)
                    break;
                D_801310EC[o->subtype](o);
                goto chk;
            case 1:
                if (ObjCullRegister(o) == 0)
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
            ObjCullRegister(o);
            if (o->b9f == 0) {
                WD2(o) = o->h->p.whole;
                o->b9f = 0xf;
            } else {
                o->h->p.whole = (short)(WD2(o) - 2) + (Rand() & 3);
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
                ObjCullRegister(o);
                break;
            }
            komaPigHit(o);
            ObjCullRegister(o);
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
            ObjCullRegister(o);
            break;
        case 2:
            komaPigDefeated(o);
            if (ObjCullRegister(o) == 0)
                o->b04 = 3;
            break;
        }
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
#endif
