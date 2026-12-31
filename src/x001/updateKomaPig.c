// FUNC 8012efc4 1156 X001
// MATCHING 8012efc4 1156
// VERSION SLPS_01144 x01 8012D8A0 1156
// VERSION SCUS_94236 x01 8012E2FC 1156
#include "camera.h"
#if defined(VERSION_SLPS_01144) || defined(VERSION_SCUS_94236)
// Japanese version of PAL x001 8012EFC4 (x001/updateKomaPig.c): 160 -> 152.
#include "spad.h"
#include "gvars.h"
#include "TOBJ.H"

typedef struct { TObj o; char pc0[0x12]; unsigned short d2; } TObjX;
typedef void (*Fn)(TObj *);

extern int DAT_1f8002d0[];
extern Fn D_8013C8FC[];
extern int ObjCullRegister(TObj *);
extern unsigned int Rand(void);
extern void despawnObjectOffscreenMargin(TObj *, int);
extern void komaPigSubtype05Step(TObj *);
extern void komaPigMove(TObj *);
extern void komaPigLeapAtPlayer(TObj *);
extern void komaPigHit(TObj *);
extern void komaPigGrabbed(TObj *);
extern void komaPigDefeated(TObj *);
extern void komaPigGrabbedB(TObj *);
extern void freeObjectLayer2(TObj *);

/* Handler of the Koma pig in area 0: start by variant, normal states, hit, held and thrown. */
void updateKomaPig(TObjX *e)
{
    TObj *o = &e->o;
    unsigned char *q = (unsigned char *)&o->wb4;
    int k;

    switch (o->b04) {
    case 0:
        switch (o->step) {
        case 0:
            if (o->animFrame != 0)
                o->wb8 = -0x10;
            else
                o->wb8 = 0x10;
            o->box0 = 0xa;
            o->box1 = 0x14;
            o->box2 = 0x10;
            o->box3 = 0x20;
            o->d3c = DAT_1f8002d0[0];
            o->w1e = 1;
            o->b0a = 2;
            o->b0d = 0;
            o->b69 = 0;
            o->b68 = 0;
            *(signed char *)&o->b0f = -9;
            q[1] = 0;
            o->d8c = 0;
            o->w98 = 3;
            o->anim = 0;
            o->step++;
            break;
        case 1:
            o->b04++;
            o->step = 2;
            break;
        }
        break;
    case 1:
        if (GVARS.b42 != 0) {
            if (o->visible != 0)
                ObjCullRegister(o);
            break;
        }
        if (o->b9e == 0) {
            switch (o->step) {
            case 0:
            case 1:
            case 2:
                D_8013C8FC[o->subtype](o);
                if (o->b0c != 0)
                    break;
                goto chk;
            case 3:
                ObjCullRegister(o);
                switch (o->state) {
                case 0:
                    komaPigSubtype05Step(o);
                    break;
                case 1:
                case 2:
                case 3:
                case 4:
                case 5:
                case 6:
                case 7:
                case 8:
                    komaPigMove(o);
                    break;
                case 9:
                    komaPigLeapAtPlayer(o);
                    break;
                }
                if (o->b0c == 0) {
                    if (((SPAD.s1f8 + SPAD.i198) & 0xf) == 0)
                        despawnObjectOffscreenMargin(o, 0x50);
                    break;
                }
            chk:
                if (((SPAD.s1f8 + SPAD.i198) & 0xf) == 0 && CAMERA_SCROLL.maxY + 0x98 < o->y.p.whole)
                    o->b04 = 3;
                break;
            }
        } else {
            ObjCullRegister(o);
            if (o->b9f == 0) {
                e->d2 = o->h->p.whole;
                o->b9f = 0xf;
            } else {
                k = 2;
                o->h->p.whole = e->d2 - k + (Rand() & 3);
                if (--o->b9f == 0) {
                    o->b9e = 0;
                    o->h->p.whole = e->d2;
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
        case 3:
            komaPigGrabbedB(o);
            ObjCullRegister(o);
            break;
        }
        break;
    case 3:
        if (o->subtype == 8 && o->b0c == 0)
            (*(short *)o->d94)--;
        freeObjectLayer2(o);
        break;
    }
}
#else
#include "spad.h"
#include "gvars.h"
#include "TOBJ.H"

typedef struct { TObj o; char pc0[0x12]; unsigned short d2; } TObjX;
typedef void (*Fn)(TObj *);

extern int DAT_1f8002d0[];
extern void komaPigDropIn();
static Fn D_8013C8FC[11] = {
    (Fn)komaPigDropIn, (Fn)komaPigDropIn, (Fn)komaPigDropIn, (Fn)komaPigDropIn,
    (Fn)komaPigDropIn, (Fn)komaPigDropIn, (Fn)komaPigDropIn, (Fn)komaPigDropIn,
    (Fn)komaPigDropIn, (Fn)komaPigDropIn, (Fn)komaPigDropIn,
};
extern int ObjCullRegister(TObj *);
extern unsigned int Rand(void);
extern void despawnObjectOffscreenMargin(TObj *, int);
extern void komaPigIdle(TObj *);
extern void komaPigMove(TObj *);
extern void komaPigLeapAtPlayer(TObj *);
extern void komaPigHit(TObj *);
extern void komaPigGrabbed(TObj *);
extern void komaPigDefeated(TObj *);
extern void komaPigGrabbedB(TObj *);
extern void freeObjectLayer2(TObj *);

/* Handler of the Koma pig in area 0: start by variant, normal states, hit, held and thrown. */
void updateKomaPig(TObjX *e)
{
    TObj *o = &e->o;
    unsigned char *q = (unsigned char *)&o->wb4;
    int k;

    switch (o->b04) {
    case 0:
        switch (o->step) {
        case 0:
            if (o->animFrame != 0)
                o->wb8 = -0x10;
            else
                o->wb8 = 0x10;
            o->box0 = 0xa;
            o->box1 = 0x14;
            o->box2 = 0x10;
            o->box3 = 0x20;
            o->d3c = DAT_1f8002d0[0];
            o->w1e = 1;
            o->b0a = 2;
            o->b0d = 0;
            o->b69 = 0;
            o->b68 = 0;
            *(signed char *)&o->b0f = -9;
            q[1] = 0;
            o->d8c = 0;
            o->w98 = 3;
            o->anim = 0;
            o->step++;
            break;
        case 1:
            o->b04++;
            o->step = 2;
            break;
        }
        break;
    case 1:
        if (GVARS.b42 != 0) {
            if (o->visible != 0)
                ObjCullRegister(o);
            break;
        }
        if (o->b9e == 0) {
            switch (o->step) {
            case 0:
            case 1:
            case 2:
                D_8013C8FC[o->subtype](o);
                if (o->b0c != 0)
                    break;
                goto chk;
            case 3:
                ObjCullRegister(o);
                switch (o->state) {
                case 0:
                    komaPigIdle(o);
                    break;
                case 1:
                case 2:
                case 3:
                case 4:
                case 5:
                case 6:
                case 7:
                case 8:
                    komaPigMove(o);
                    break;
                case 9:
                    komaPigLeapAtPlayer(o);
                    break;
                }
                if (o->b0c == 0) {
                    if (((SPAD.s1f8 + SPAD.i198) & 0xf) == 0)
                        despawnObjectOffscreenMargin(o, 0x50);
                    break;
                }
            chk:
                if (((SPAD.s1f8 + SPAD.i198) & 0xf) == 0 && CAMERA_SCROLL.maxY + 0xa0 < o->y.p.whole)
                    o->b04 = 3;
                break;
            }
        } else {
            ObjCullRegister(o);
            if (o->b9f == 0) {
                e->d2 = o->h->p.whole;
                o->b9f = 0xf;
            } else {
                k = 2;
                o->h->p.whole = e->d2 - k + (Rand() & 3);
                if (--o->b9f == 0) {
                    o->b9e = 0;
                    o->h->p.whole = e->d2;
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
        case 3:
            komaPigGrabbedB(o);
            ObjCullRegister(o);
            break;
        }
        break;
    case 3:
        if (o->subtype == 8 && o->b0c == 0)
            (*(short *)o->d94)--;
        freeObjectLayer2(o);
        break;
    }
}
#endif
