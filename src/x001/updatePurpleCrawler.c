// FUNC 8012b2d4 2116 X001
// MATCHING 8012b2d4 2116
// VERSION SLPS_01144 x01 80129C08 2116
// VERSION SCUS_94236 x01 8012A60C 2116
#include "camera.h"
#if defined(VERSION_SLPS_01144) || defined(VERSION_SCUS_94236)
// Japanese version of PAL x001 8012B2D4 (x001/updatePurpleCrawler.c): 160 -> 152.
#include "spad.h"
#include "gcd.h"
#include "gvars.h"
#include "TOBJ.H"

extern int CAMERA_TARGET_H_FIX;
extern void *D_8013FC90[], *D_8013FC94[], *D_8013FCB0[];
extern short COLLISION_HIT_HEIGHT;
extern short COLLISION_HIT_SURFACE;
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern int ObjCullRegister(TObj *);
extern int Rand(void);
extern int isObjectInView(TObj *);
extern void spawnItemNotification(int, int);
extern short TileCollideAt(TObj *, short, short);
extern void purpleCrawlerIdle(TObj *);
extern void purpleCrawlerWalk(TObj *);
extern void purpleCrawlerClimb(TObj *);
extern void purpleCrawlerJump(TObj *);
extern void purpleCrawlerFall(TObj *);
extern void purpleCrawlerRun(TObj *);
extern void purpleCrawlerCarryPlayer(TObj *);
extern void purpleCrawlerDrop(TObj *);
extern void purpleCrawlerCrawlWall(TObj *);
extern void purpleCrawlerHit(TObj *);
extern void purpleCrawlerDefeated(TObj *);

/* Sets an animation of the object. */
static __inline__ void setAnim(TObj *o, void *a)
{
    o->anim = a;
    AnimLoadDuration(o);
}

/* Handles the landing on the ground. */
static __inline__ int land(TObj *o)
{
    if (o->b69 == 1) {
        o->wae = -1;
        o->wb2 = 0;
        o->b69 = 0;
        o->wba = 1;
        return 1;
    }
    if (TileCollideAt(o, o->h->p.whole, o->y.p.whole + 0x10)) {
        o->b69 = 0;
        o->wba = 0;
        o->wb2 = COLLISION_HIT_HEIGHT;
        o->wae = COLLISION_HIT_SURFACE;
        o->d8c = (-COLLISION_HIT_HEIGHT << 2) & 0xff;
        return 1;
    }
    return 0;
}

/* Sets the collision box of the object. */
static __inline__ void setbox(TObj *o, short a, short b, short c, short d)
{
    o->box0 = a; o->box1 = b; o->box2 = c; o->box3 = d;
}

/* Sets four values of the object. */
static __inline__ void setw(TObj *o, short a, short b, short c, short d)
{
    o->w48 = a; o->w4a = b; o->w4e = c; o->w50 = d;
}

typedef struct { TObj t; char pad[0xd2 - 0xc0]; unsigned short wd2; } BX;
#define o (&b->t)
/* Handler of the purple crawler, an enemy with many legs: normal states, hit, held and defeated. */
void updatePurpleCrawler(BX *b)
{
    short *q = &o->wb4;

    switch (o->b04) {
    case 0:
        if (o->step == 0) {
            q[3] = 0;
            q[0] = o->h->p.whole;
            q[1] = o->y.p.whole;
            q[2] = o->d->p.whole;
            o->d3c = ((int*)&SPAD.i2d0)[0];
            o->w22 = 0;
            o->b0d = 0;
            o->b68 = 0;
            o->w1e = 1;
            o->ba7 = 0;
            q[4] = 0;
            setw(o, 0xc, 0x18, 7, 0xe);
            setbox(o, 0xc, 0x18, 0x10, 0x20);
            o->step++;
        } else {
            o->active = 1;
            *(signed char *)&o->b0f = -9;
            o->b6a = 0;
            o->b9e = 0;
            o->b69 = 0;
            o->wb0 = 0;
            o->d8c = 0;
            o->d88 = 0;
            o->d84 = 0;
            o->w22 = 0;
            o->step = 0;
            o->w98 = 3;
            o->w9a = 3;
            o->anim = 0;
            o->b04++;
        }
        break;
    case 1:
        if (o->b0c == 1 && GCD.bceae == 1) {
            o->b04 = 5;
            o->step = 0;
            o->state = 0;
            o->substep = 0;
            break;
        }
        if (GVARS.b42) {
            ObjCullRegister(o);
            break;
        }
        ObjCullRegister(o);
        if (o->b9e == 0) {
            switch (o->step) {
            case 0: purpleCrawlerIdle(o); break;
            case 1: purpleCrawlerWalk(o); break;
            case 2: purpleCrawlerClimb(o); break;
            case 3: purpleCrawlerJump(o); break;
            case 4: purpleCrawlerFall(o); break;
            case 5: purpleCrawlerRun(o); break;
            case 6: purpleCrawlerCarryPlayer(o); break;
            case 7: purpleCrawlerDrop(o); break;
            case 8: purpleCrawlerCrawlWall(o); break;
            }
            if (((SPAD.s1f8 + SPAD.i198) & 7) == 0) {
                if (o->y.p.whole > CAMERA_SCROLL.maxY + 0x98 ||
                    (unsigned short)(o->h->p.whole + 0xaa - CAMERA_SCROLL.minX) > CAMERA_SCROLL.maxX + 0xb0) {
                    o->b04 = 3;
                    o->active = 2;
                    o->visible = 0;
                }
            }
        } else if (o->b9f == 0) {
            short t = o->h->p.whole;
            o->b9f = 0xf;
            b->wd2 = t;
        } else {
            { int r = Rand() & 3; o->h->p.whole = (short)(b->wd2 - 2) + r; }
            if (--o->b9f == 0) {
                o->b9e = 0;
                o->h->p.whole = b->wd2;
            }
        }
        o->b9d = 0;
        break;
    case 2:
        switch (o->step) {
        case 0:
            purpleCrawlerHit(o);
            ObjCullRegister(o);
            break;
        case 1:
            switch (o->state) {
            case 0:
                o->b9c = 0;
                spawnItemNotification(1, 6);
                o->box2 = 4;
                o->box3 = 0x14;
                o->wac = 8;
                o->state++;
                o->anim = D_8013FC90[0];
                AnimLoadDuration(o);
                break;
            case 1:
                break;
            case 2:
                o->state++;
                o->wac = 9;
                o->anim = D_8013FC94[0];
                AnimLoadDuration(o);
                break;
            }
            ObjCullRegister(o);
            break;
        case 2:
            purpleCrawlerDefeated(o);
            if (!ObjCullRegister(o)) o->b04 = 3;
            break;
        }
        break;
    case 3:
        *(signed char *)&o->b0f = -9;
        o->b0b = 0;
        o->h->p.whole = q[0];
        o->y.p.whole = q[1];
        o->d->p.whole = q[2];
        o->b04++;
        break;
    case 4:
        if (o->b0c == 1 && GCD.bceae == 1) {
            o->b04 = 5;
            o->step = 0;
            o->state = 0;
            o->substep = 0;
            break;
        }
        if (((SPAD.s1f8 + SPAD.i198) & 0xf) == 0 && !isObjectInView(o)) {
            o->box2 = 0x10;
            o->box3 = 0x20;
            o->b04 = 0;
            o->step = 1;
            o->state = 0;
            o->substep = 0;
        }
        break;
    case 5:
        ObjCullRegister(o);
        switch (o->step) {
        case 0:
            o->h->p.whole = 0x304;
            o->y.p.whole = -0x1da;
            o->d->p.whole = q[2];
            o->active = 3;
            *(signed char *)&o->b0f = -9;
            o->box2 = 0x10;
            o->box3 = 0x20;
            o->b9e = 0;
            o->b6a = 0;
            o->b69 = 0;
            o->wb0 = 0;
            o->d8c = 0;
            o->step++;
            q[4] = 0;
            o->wac = 0x10;
            setAnim(o, D_8013FCB0[0]);
            break;
        case 1:
            AnimAdvance(o);
            if (GCD.bceae == 2) o->step++;
            break;
        case 2:
            AnimAdvance(o);
            if (GCD.bceae == 3) o->step++;
            CAMERA_TARGET_H_FIX = o->h->raw;
            SPAD.i190 = o->y.raw;
            break;
        case 3:
            AnimAdvance(o);
            o->y.p.whole -= 4;
            if (o->y.p.whole < -0x3ac) {
                o->velV = -0x400;
                o->step++;
            }
            o->d8c = (o->d8c - 6) & 0xff;
            CAMERA_TARGET_H_FIX = o->h->raw;
            SPAD.i190 = o->y.raw;
            break;
        case 4:
            AnimAdvance(o);
            o->velV += 0x10;
            o->y.raw += o->velV << 8;
            if (o->velV > 0) {
                o->b69 = 0;
                o->step++;
            }
            o->d8c = (o->d8c - 6) & 0xff;
            CAMERA_TARGET_H_FIX = o->h->raw;
            SPAD.i190 = o->y.raw;
            break;
        case 5:
            AnimAdvance(o);
            o->velV += 0x10;
            if (o->velV > 0x400) o->velV = 0x400;
            o->y.raw += o->velV << 8;
            o->d8c = (o->d8c - 6) & 0xff;
            CAMERA_TARGET_H_FIX = o->h->raw;
            SPAD.i190 = o->y.raw;
            if (land(o)) o->step++;
            break;
        case 6:
            AnimAdvance(o);
            break;
        }
        break;
    }
}
#else
#include "spad.h"
#include "gcd.h"
#include "gvars.h"
#include "TOBJ.H"

extern int CAMERA_TARGET_H_FIX;
extern void *D_8013FC90[], *D_8013FC94[], *D_8013FCB0[];
extern short COLLISION_HIT_HEIGHT;
extern short COLLISION_HIT_SURFACE;
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern int ObjCullRegister(TObj *);
extern int Rand(void);
extern int isObjectInView(TObj *);
extern void spawnItemNotification(int, int);
extern short TileCollideAt(TObj *, short, short);
extern void purpleCrawlerIdle(TObj *);
extern void purpleCrawlerWalk(TObj *);
extern void purpleCrawlerClimb(TObj *);
extern void purpleCrawlerJump(TObj *);
extern void purpleCrawlerFall(TObj *);
extern void purpleCrawlerRun(TObj *);
extern void purpleCrawlerCarryPlayer(TObj *);
extern void purpleCrawlerDrop(TObj *);
extern void purpleCrawlerCrawlWall(TObj *);
extern void purpleCrawlerHit(TObj *);
extern void purpleCrawlerDefeated(TObj *);

/* Sets an animation of the object. */
static __inline__ void setAnim(TObj *o, void *a)
{
    o->anim = a;
    AnimLoadDuration(o);
}

/* Handles the landing on the ground. */
static __inline__ int land(TObj *o)
{
    if (o->b69 == 1) {
        o->wae = -1;
        o->wb2 = 0;
        o->b69 = 0;
        o->wba = 1;
        return 1;
    }
    if (TileCollideAt(o, o->h->p.whole, o->y.p.whole + 0x10)) {
        o->b69 = 0;
        o->wba = 0;
        o->wb2 = COLLISION_HIT_HEIGHT;
        o->wae = COLLISION_HIT_SURFACE;
        o->d8c = (-COLLISION_HIT_HEIGHT << 2) & 0xff;
        return 1;
    }
    return 0;
}

/* Sets the collision box of the object. */
static __inline__ void setbox(TObj *o, short a, short b, short c, short d)
{
    o->box0 = a; o->box1 = b; o->box2 = c; o->box3 = d;
}

/* Sets four values of the object. */
static __inline__ void setw(TObj *o, short a, short b, short c, short d)
{
    o->w48 = a; o->w4a = b; o->w4e = c; o->w50 = d;
}

typedef struct { TObj t; char pad[0xd2 - 0xc0]; unsigned short wd2; } BX;
#define o (&b->t)
/* Handler of the purple crawler, an enemy with many legs: normal states, hit, held and defeated. */
void updatePurpleCrawler(BX *b)
{
    short *q = &o->wb4;

    switch (o->b04) {
    case 0:
        if (o->step == 0) {
            q[3] = 0;
            q[0] = o->h->p.whole;
            q[1] = o->y.p.whole;
            q[2] = o->d->p.whole;
            o->d3c = ((int*)&SPAD.i2d0)[0];
            o->w22 = 0;
            o->b0d = 0;
            o->b68 = 0;
            o->w1e = 1;
            o->ba7 = 0;
            q[4] = 0;
            setw(o, 0xc, 0x18, 7, 0xe);
            setbox(o, 0xc, 0x18, 0x10, 0x20);
            o->step++;
        } else {
            o->active = 1;
            *(signed char *)&o->b0f = -9;
            o->b6a = 0;
            o->b9e = 0;
            o->b69 = 0;
            o->wb0 = 0;
            o->d8c = 0;
            o->d88 = 0;
            o->d84 = 0;
            o->w22 = 0;
            o->step = 0;
            o->w98 = 3;
            o->w9a = 3;
            o->anim = 0;
            o->b04++;
        }
        break;
    case 1:
        if (o->b0c == 1 && GCD.bceae == 1) {
            o->b04 = 5;
            o->step = 0;
            o->state = 0;
            o->substep = 0;
            break;
        }
        if (GVARS.b42) {
            ObjCullRegister(o);
            break;
        }
        ObjCullRegister(o);
        if (o->b9e == 0) {
            switch (o->step) {
            case 0: purpleCrawlerIdle(o); break;
            case 1: purpleCrawlerWalk(o); break;
            case 2: purpleCrawlerClimb(o); break;
            case 3: purpleCrawlerJump(o); break;
            case 4: purpleCrawlerFall(o); break;
            case 5: purpleCrawlerRun(o); break;
            case 6: purpleCrawlerCarryPlayer(o); break;
            case 7: purpleCrawlerDrop(o); break;
            case 8: purpleCrawlerCrawlWall(o); break;
            }
            if (((SPAD.s1f8 + SPAD.i198) & 7) == 0) {
                if (o->y.p.whole > CAMERA_SCROLL.maxY + 0xa0 ||
                    (unsigned short)(o->h->p.whole + 0xaa - CAMERA_SCROLL.minX) > CAMERA_SCROLL.maxX + 0xb0) {
                    o->b04 = 3;
                    o->active = 2;
                    o->visible = 0;
                }
            }
        } else if (o->b9f == 0) {
            short t = o->h->p.whole;
            o->b9f = 0xf;
            b->wd2 = t;
        } else {
            { int r = Rand() & 3; o->h->p.whole = (short)(b->wd2 - 2) + r; }
            if (--o->b9f == 0) {
                o->b9e = 0;
                o->h->p.whole = b->wd2;
            }
        }
        o->b9d = 0;
        break;
    case 2:
        switch (o->step) {
        case 0:
            purpleCrawlerHit(o);
            ObjCullRegister(o);
            break;
        case 1:
            switch (o->state) {
            case 0:
                o->b9c = 0;
                spawnItemNotification(1, 6);
                o->box2 = 4;
                o->box3 = 0x14;
                o->wac = 8;
                o->state++;
                o->anim = D_8013FC90[0];
                AnimLoadDuration(o);
                break;
            case 1:
                break;
            case 2:
                o->state++;
                o->wac = 9;
                o->anim = D_8013FC94[0];
                AnimLoadDuration(o);
                break;
            }
            ObjCullRegister(o);
            break;
        case 2:
            purpleCrawlerDefeated(o);
            if (!ObjCullRegister(o)) o->b04 = 3;
            break;
        }
        break;
    case 3:
        *(signed char *)&o->b0f = -9;
        o->b0b = 0;
        o->h->p.whole = q[0];
        o->y.p.whole = q[1];
        o->d->p.whole = q[2];
        o->b04++;
        break;
    case 4:
        if (o->b0c == 1 && GCD.bceae == 1) {
            o->b04 = 5;
            o->step = 0;
            o->state = 0;
            o->substep = 0;
            break;
        }
        if (((SPAD.s1f8 + SPAD.i198) & 0xf) == 0 && !isObjectInView(o)) {
            o->box2 = 0x10;
            o->box3 = 0x20;
            o->b04 = 0;
            o->step = 1;
            o->state = 0;
            o->substep = 0;
        }
        break;
    case 5:
        ObjCullRegister(o);
        switch (o->step) {
        case 0:
            o->h->p.whole = 0x304;
            o->y.p.whole = -0x1da;
            o->d->p.whole = q[2];
            o->active = 3;
            *(signed char *)&o->b0f = -9;
            o->box2 = 0x10;
            o->box3 = 0x20;
            o->b9e = 0;
            o->b6a = 0;
            o->b69 = 0;
            o->wb0 = 0;
            o->d8c = 0;
            o->step++;
            q[4] = 0;
            o->wac = 0x10;
            setAnim(o, D_8013FCB0[0]);
            break;
        case 1:
            AnimAdvance(o);
            if (GCD.bceae == 2) o->step++;
            break;
        case 2:
            AnimAdvance(o);
            if (GCD.bceae == 3) o->step++;
            CAMERA_TARGET_H_FIX = o->h->raw;
            SPAD.i190 = o->y.raw;
            break;
        case 3:
            AnimAdvance(o);
            o->y.p.whole -= 4;
            if (o->y.p.whole < -0x3ac) {
                o->velV = -0x400;
                o->step++;
            }
            o->d8c = (o->d8c - 6) & 0xff;
            CAMERA_TARGET_H_FIX = o->h->raw;
            SPAD.i190 = o->y.raw;
            break;
        case 4:
            AnimAdvance(o);
            o->velV += 0x10;
            o->y.raw += o->velV << 8;
            if (o->velV > 0) {
                o->b69 = 0;
                o->step++;
            }
            o->d8c = (o->d8c - 6) & 0xff;
            CAMERA_TARGET_H_FIX = o->h->raw;
            SPAD.i190 = o->y.raw;
            break;
        case 5:
            AnimAdvance(o);
            o->velV += 0x10;
            if (o->velV > 0x400) o->velV = 0x400;
            o->y.raw += o->velV << 8;
            o->d8c = (o->d8c - 6) & 0xff;
            CAMERA_TARGET_H_FIX = o->h->raw;
            SPAD.i190 = o->y.raw;
            if (land(o)) o->step++;
            break;
        case 6:
            AnimAdvance(o);
            break;
        }
        break;
    }
}
#endif
