// FUNC 8012e1c0 772 X000
// MATCHING 8012e1c0 772
// VERSION SLPM_80165 x00 80123F3C 764
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x000 8012E1C0 (updateEgg.c): the spawned object starts at this object, not at the player.
#include "TOBJ.H"
#include "raw7.h"
extern void ObjCullRegister(TObj *);
extern int isObjectInView(TObj *);
extern void AnimLoadDuration(TObj *);
extern void freeObjectLayer2(TObj *);
extern TObj *allocObjectLayer2(void);
extern TObj *allocObjectLayer1(void);
extern void *EGG_ANIM;
extern int DAT_1f8002d4;
extern unsigned char DAT_8009d2ae[];
extern int PLAYER_POS, PLAYER_Y_FIX, DAT_800a6050;

typedef struct { int a, b, c; } V3;

/* Handler of an egg, which breaks when hit and lets out what it holds. */
void updateEgg(TObj *o)
{
    TObj *n;
    unsigned char d;

    switch (o->b04) {
    case 0:
        switch (o->step) {
        case 0:
            o->box0 = 0x14;
            o->box1 = 0x28;
            o->box2 = 0x18;
            S16(o, 0x72) = 0x30;
            o->d3c = DAT_1f8002d4;
            o->step++;
            o->w1e = 10;
            o->b0d = 0;
            o->b0a = 0;
            o->b69 = 0;
            o->b68 = 0;
            o->b0f = 0;
            if ((DAT_8009d2ae[0] >> o->subtype) & 1) {
                n = allocObjectLayer2();
                if (n != 0) {
                    n->active = 1;
                    n->type = 3;
                    n->subtype = o->subtype;
                    n->b0c = o->b0c;
                    *(V3 *)&n->a = *(V3 *)&o->a;
                    n->b6b = o->b6b;
                    d = o->b1d;
                    n->w7a = 0;
                    n->b1d = d;
                }
                o->b04 = 3;
            }
            break;
        case 1:
            if (isObjectInView(o)) {
                o->step = 0;
                o->state = 0;
                o->substep = 0;
                o->b04++;
            }
            break;
        }
        break;
    case 1:
        ObjCullRegister(o);
        if (o->visible) {
            if (o->step == 0) {
                if (o->state == 0) {
                    o->b69 = 0;
                    o->anim = EGG_ANIM;
                    AnimLoadDuration(o);
                    o->state++;
                }
            }
        }
        break;
    case 2:
        ObjCullRegister(o);
        if (o->visible) {
            switch (o->step) {
            case 0:
                o->anim = EGG_ANIM;
                AnimLoadDuration(o);
                o->step = 1;
                break;
            case 1:
                break;
            case 2:
                n = allocObjectLayer1();
                if (n != 0) {
                    n->active = 1;
                    n->type = 2;
                    n->animFrame = (o->animFrame & 1) | 2;
                    *(V3 *)&n->a = *(V3 *)&o->a;
                    n->subtype = o->subtype;
                    n->b0c = o->b0c;
                    n->b6b = o->b6b;
                    n->b1d = o->b1d;
                }
                o->b04 = 3;
                break;
            }
        }
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
#else
#include "TOBJ.H"
#include "raw7.h"
extern void ObjCullRegister(TObj *);
extern int isObjectInView(TObj *);
extern void AnimLoadDuration(TObj *);
extern void freeObjectLayer2(TObj *);
extern TObj *allocObjectLayer2(void);
extern TObj *allocObjectLayer1(void);
extern void *EGG_ANIM;
extern int DAT_1f8002d4;
extern unsigned char DAT_8009d2ae[];
extern int PLAYER_POS, PLAYER_Y_FIX, DAT_800a6050;

typedef struct { int a, b, c; } V3;

/* Handler of an egg, which breaks when hit and lets out what it holds. */
void updateEgg(TObj *o)
{
    TObj *n;
    unsigned char d;

    switch (o->b04) {
    case 0:
        switch (o->step) {
        case 0:
            o->box0 = 0x14;
            o->box1 = 0x28;
            o->box2 = 0x18;
            S16(o, 0x72) = 0x30;
            o->d3c = DAT_1f8002d4;
            o->step++;
            o->w1e = 10;
            o->b0d = 0;
            o->b0a = 0;
            o->b69 = 0;
            o->b68 = 0;
            o->b0f = 0;
            if ((DAT_8009d2ae[0] >> o->subtype) & 1) {
                n = allocObjectLayer2();
                if (n != 0) {
                    n->active = 1;
                    n->type = 3;
                    n->subtype = o->subtype;
                    n->b0c = o->b0c;
                    *(V3 *)&n->a = *(V3 *)&o->a;
                    n->b6b = o->b6b;
                    d = o->b1d;
                    n->w7a = 0;
                    n->b1d = d;
                }
                o->b04 = 3;
            }
            break;
        case 1:
            if (isObjectInView(o)) {
                o->step = 0;
                o->state = 0;
                o->substep = 0;
                o->b04++;
            }
            break;
        }
        break;
    case 1:
        ObjCullRegister(o);
        if (o->visible) {
            if (o->step == 0) {
                if (o->state == 0) {
                    o->b69 = 0;
                    o->anim = EGG_ANIM;
                    AnimLoadDuration(o);
                    o->state++;
                }
            }
        }
        break;
    case 2:
        ObjCullRegister(o);
        if (o->visible) {
            switch (o->step) {
            case 0:
                o->anim = EGG_ANIM;
                AnimLoadDuration(o);
                o->step = 1;
                break;
            case 1:
                break;
            case 2:
                n = allocObjectLayer1();
                if (n != 0) {
                    n->active = 1;
                    n->type = 2;
                    n->animFrame = (o->animFrame & 1) | 2;
                    *(V3 *)&n->a = *(V3 *)&PLAYER_POS;
                    n->subtype = o->subtype;
                    n->b0c = o->b0c;
                    n->b6b = o->b6b;
                    n->b1d = o->b1d;
                }
                o->b04 = 3;
                break;
            }
        }
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
#endif
