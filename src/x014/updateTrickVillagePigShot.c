// FUNC 801206c0 1428 X014
// MATCHING 801206c0 1428
// VERSION SLPS_01144 x14 8011D9D8 1428
// VERSION SCUS_94236 x14 8011FA04 1428
#include "camera.h"
#if defined(VERSION_SLPS_01144) || defined(VERSION_SCUS_94236)
#include "gvars.h"
#include "TOBJ.H"

extern TObj PLAYER;
extern int DAT_1f8002dc[];
extern void *D_80129F9C[];
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern int ObjCullRegister(TObj *);
extern short probeCollisionAtDepthB(TObj *, short, short);
extern void despawnObjectOffscreenMargin(TObj *, int);
extern void freeObjectLayer2(TObj *);

/* Checks if the two collision boxes overlap. */
static __inline__ int touch(TObj *o, TObj *p)
{
    if ((unsigned short)(p->h->p.whole - o->h->p.whole + (o->box0 + p->box0)) > o->box1 + p->box1)
        return 0;
    return !((unsigned short)(p->y.p.whole - o->y.p.whole + (o->box2 + p->box2)) > p->box3 + o->box3 + 0x40);
}

/* Checks if the object is outside the room. */
static __inline__ int out(TObj *o)
{
    if (o->h->p.whole < CAMERA_SCROLL.minX - 0xa0)
        return 1;
    if (CAMERA_SCROLL.maxX + 0xa0 < o->h->p.whole)
        return 1;
    if (CAMERA_SCROLL.maxY + 0x78 < o->y.p.whole)
        return 1;
    return o->y.p.whole < CAMERA_SCROLL.minY - 0x78;
}

/* Handler of the large shot of the Evil Pig of Trick Village, which can carry the player away. */
void updateTrickVillagePigShot(TObj *o)
{
    TObj *p = &PLAYER;
    short d, v;
    int t;

    switch (o->b04) {
    case 0:
        o->b04++;
        o->box0 = 0x18;
        o->box1 = 0x30;
        o->box2 = 0x40;
        o->box3 = 0x70;
        *(signed char *)&o->b0f = -0x10;
        o->velX = 0x80;
        o->b0a = 0xa;
        o->w1e = 1;
        o->b0d = 0x80;
        o->b6a = 0;
        o->ba5 = 0;
        o->ba6 = 0;
        o->ba7 = 0;
        o->animFrame = 0;
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        o->d3c = DAT_1f8002dc[0];
        o->anim = D_80129F9C[o->subtype];
        AnimLoadDuration(o);
        o->timer = 20;
        if (*(unsigned short *)&o->wb4)
            o->velH = -0x200;
        else
            o->velH = 0x200;
        o->velV = 0;
        o->w22 = 0;
        break;
    case 1:
        if (GVARS.b42 == 1) {
            ObjCullRegister(o);
            break;
        }
        ObjCullRegister(o);
        AnimAdvance(o);
        if (o->step != 0)
            break;
        if (o->timer == 0) {
            o->ba5 += 2;
            if (o->ba5 >= 0xc0)
                *(signed char *)&o->ba5 = -0x40;
            v = o->velV + 8;
            o->velV = v;
            t = o->ba5;
            *((unsigned char *)o + 0xa5) = t;
            *((unsigned char *)o + 0xa6) = t;
            if (v > 0x100)
                o->velV = 0x100;
            if (o->velH < 0) {
                o->velH += 8;
                if (o->velH >= -0x100)
                    o->velH = -0x100;
            } else {
                o->velH -= 8;
                if (o->velH <= 0x100)
                    o->velH = 0x100;
            }
        } else {
            o->timer--;
        }
        o->h->raw += o->velH << 8;
        o->y.raw -= o->velV << 8;
        if (probeCollisionAtDepthB(o, o->h->p.whole, o->y.p.whole)) {
            o->active = 2;
            o->b04 = 2;
            o->step = 0;
            o->state = 0;
        } else {
            if (out(o)) {
                o->active = 2;
                o->b04 = 3;
            }
        }
        if (o->b6a == 0)
            break;
        p->h->raw += o->velH << 8;
        p->y.raw -= o->velV << 8;
        p->active = 6;
        if (o->subtype)
            p->d8c += 0x14;
        else
            p->d8c -= 0x14;
        p->d8c = (unsigned char)p->d8c;
        if (o->h->p.whole != p->h->p.whole) {
            if (p->h->p.whole < o->h->p.whole) {
                t = (short)(o->h->p.whole - p->h->p.whole);
                if (t >= 4)
                    d = 3;
                else
                    d = t;
            } else {
                t = (short)(o->h->p.whole - p->h->p.whole);
                d = (t < -3) ? -3 : t;
            }
        } else
            d = 0;
        p->h->p.whole += d;
        p->y.p.whole += 6;
        if (probeCollisionAtDepthB(p, p->h->p.whole, p->y.p.whole)) {
            p->y.p.whole -= 6;
            o->b04 = 2;
        }
        if (touch(o, p) && o->b04 == 1)
            break;
        p->active = 1;
        p->b04 = 1;
        p->step = 0x3e;
        p->state = 0;
        o->active = 2;
        o->b04 = 2;
        o->step = 0;
        o->state = 0;
        o->b6a = 0;
        break;
    case 2:
        if (GVARS.b42 == 1) {
            ObjCullRegister(o);
            break;
        }
        ObjCullRegister(o);
        AnimAdvance(o);
        o->velX -= 4;
        if (o->velX < 0) {
            o->velX = 0;
            o->b04++;
        } else {
            despawnObjectOffscreenMargin(o, 0x50);
        }
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
#else
#include "gvars.h"
#include "TOBJ.H"

extern TObj PLAYER;
extern int DAT_1f8002dc[];
extern void *D_80129F9C[];
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern int ObjCullRegister(TObj *);
extern short probeCollisionAtDepthB(TObj *, short, short);
extern void despawnObjectOffscreenMargin(TObj *, int);
extern void freeObjectLayer2(TObj *);

/* Checks if the two collision boxes overlap. */
static __inline__ int touch(TObj *o, TObj *p)
{
    if ((unsigned short)(p->h->p.whole - o->h->p.whole + (o->box0 + p->box0)) > o->box1 + p->box1)
        return 0;
    return !((unsigned short)(p->y.p.whole - o->y.p.whole + (o->box2 + p->box2)) > p->box3 + o->box3 + 0x40);
}

/* Checks if the object is outside the room. */
static __inline__ int out(TObj *o)
{
    if (o->h->p.whole < CAMERA_SCROLL.minX - 0xa0)
        return 1;
    if (CAMERA_SCROLL.maxX + 0xa0 < o->h->p.whole)
        return 1;
    if (CAMERA_SCROLL.maxY + 0x80 < o->y.p.whole)
        return 1;
    return o->y.p.whole < CAMERA_SCROLL.minY - 0x80;
}

/* Handler of the large shot of the Evil Pig of Trick Village, which can carry the player away. */
void updateTrickVillagePigShot(TObj *o)
{
    TObj *p = &PLAYER;
    short d, v;
    int t;

    switch (o->b04) {
    case 0:
        o->b04++;
        o->box0 = 0x18;
        o->box1 = 0x30;
        o->box2 = 0x40;
        o->box3 = 0x70;
        *(signed char *)&o->b0f = -0x10;
        o->velX = 0x80;
        o->b0a = 0xa;
        o->w1e = 1;
        o->b0d = 0x80;
        o->b6a = 0;
        o->ba5 = 0;
        o->ba6 = 0;
        o->ba7 = 0;
        o->animFrame = 0;
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        o->d3c = DAT_1f8002dc[0];
        o->anim = D_80129F9C[o->subtype];
        AnimLoadDuration(o);
        o->timer = 20;
        if (*(unsigned short *)&o->wb4)
            o->velH = -0x200;
        else
            o->velH = 0x200;
        o->velV = 0;
        o->w22 = 0;
        break;
    case 1:
        if (GVARS.b42 == 1) {
            ObjCullRegister(o);
            break;
        }
        ObjCullRegister(o);
        AnimAdvance(o);
        if (o->step != 0)
            break;
        if (o->timer == 0) {
            o->ba5 += 2;
            if (o->ba5 >= 0xc0)
                *(signed char *)&o->ba5 = -0x40;
            v = o->velV + 8;
            o->velV = v;
            t = o->ba5;
            *((unsigned char *)o + 0xa5) = t;
            *((unsigned char *)o + 0xa6) = t;
            if (v > 0x100)
                o->velV = 0x100;
            if (o->velH < 0) {
                o->velH += 8;
                if (o->velH >= -0x100)
                    o->velH = -0x100;
            } else {
                o->velH -= 8;
                if (o->velH <= 0x100)
                    o->velH = 0x100;
            }
        } else {
            o->timer--;
        }
        o->h->raw += o->velH << 8;
        o->y.raw -= o->velV << 8;
        if (probeCollisionAtDepthB(o, o->h->p.whole, o->y.p.whole)) {
            o->active = 2;
            o->b04 = 2;
            o->step = 0;
            o->state = 0;
        } else {
            if (out(o)) {
                o->active = 2;
                o->b04 = 3;
            }
        }
        if (o->b6a == 0)
            break;
        p->h->raw += o->velH << 8;
        p->y.raw -= o->velV << 8;
        p->active = 6;
        if (o->subtype)
            p->d8c += 0x14;
        else
            p->d8c -= 0x14;
        p->d8c = (unsigned char)p->d8c;
        if (o->h->p.whole != p->h->p.whole) {
            if (p->h->p.whole < o->h->p.whole) {
                t = (short)(o->h->p.whole - p->h->p.whole);
                if (t >= 4)
                    d = 3;
                else
                    d = t;
            } else {
                t = (short)(o->h->p.whole - p->h->p.whole);
                d = (t < -3) ? -3 : t;
            }
        } else
            d = 0;
        p->h->p.whole += d;
        p->y.p.whole += 6;
        if (probeCollisionAtDepthB(p, p->h->p.whole, p->y.p.whole)) {
            p->y.p.whole -= 6;
            o->b04 = 2;
        }
        if (touch(o, p) && o->b04 == 1)
            break;
        p->active = 1;
        p->b04 = 1;
        p->step = 0x3e;
        p->state = 0;
        o->active = 2;
        o->b04 = 2;
        o->step = 0;
        o->state = 0;
        o->b6a = 0;
        break;
    case 2:
        if (GVARS.b42 == 1) {
            ObjCullRegister(o);
            break;
        }
        ObjCullRegister(o);
        AnimAdvance(o);
        o->velX -= 4;
        if (o->velX < 0) {
            o->velX = 0;
            o->b04++;
        } else {
            despawnObjectOffscreenMargin(o, 0x50);
        }
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
#endif
