// FUNC 8012ab64 1568 X001
// MATCHING 8012ab64 1568
// VERSION SLPS_01144 x01 801294A8 1552
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"

extern char MOVE_TABLE_2[];
extern void *PURPLE_CRAWLER_ANIMS[];
extern void *D_8013FCBC[];
extern void *D_8013FCC0[];
extern short COLLISION_HIT_HEIGHT;
extern short COLLISION_HIT_SURFACE;
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern void applyAnimVelocityX(TObj *, unsigned short);
extern void applyFrameVelocityY(TObj *);
extern short probeWallAt(TObj *, short, short, int);
extern short probeCollisionAtDepthA(TObj *, short, short);
extern short TileCollideAt(TObj *, short, short);
extern void awardAPByArea(int, short, short, short);
extern void cloneItemPickupObject(TObj *);

/* Sets an animation of the object. */
static __inline__ void setAnim(TObj *o, void *a)
{
    o->anim = a;
    AnimLoadDuration(o);
}

/* Checks if there is a wall in front of the object. */
static __inline__ short wall(TObj *o)
{
    int f;
    short d;

    f = o->w7a & 1;
    if (f) d = -0x10;
    else d = 0x10;
    if (probeWallAt(o, o->h->p.whole + d, o->y.p.whole, f)) {
        o->wba = 0;
        return 1;
    }
    return 0;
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

/* The purple crawler is hit: jumps back, falls and drops its item, or is defeated. */
void func_801294A8(TObj *o)
{
    switch (o->state) {
    case 0:
        if (o->w98 == 0) {
            o->active = 2;
            o->step = 2;
            o->animFrame = o->w7a;
            awardAPByArea(0x1f4, o->a.p.whole, o->y.p.whole, o->b.p.whole);
            break;
        }
        o->b9c = 1;
        o->d8c = 0;
        o->velV = -0x400;
        o->movetab = MOVE_TABLE_2;
        o->animFrame = 1 - o->w7a;
        o->state++;
        if (o->wac == 0xd || o->wac == 0x13) o->wac = 0xf;
        else o->wac = 0xd;
        setAnim(o, PURPLE_CRAWLER_ANIMS[o->wac]);
        break;
    case 1:
        AnimAdvance(o);
        applyAnimVelocityX(o, o->w7a);
        wall(o);
        o->velV += 0x40;
        o->y.raw += o->velV << 8;
        if (probeCollisionAtDepthA(o, o->h->p.whole, o->y.p.whole - 0x10)) o->velV = 0;
        if (o->velV > 0) {
            o->b9c = 2;
            o->state++;
        }
        break;
    case 2:
        AnimAdvance(o);
        o->velV += 0x40;
        if (o->velV > 0x400) o->velV = 0x400;
        o->y.raw += o->velV << 8;
        applyAnimVelocityX(o, o->w7a);
        wall(o);
        if (land(o)) {
            o->velH = 0x180;
            o->state++;
        }
        break;
    case 3:
        applyFrameVelocityY(o);
        land(o);
        if (o->w7a & 1) o->h->raw -= o->velH << 8;
        else o->h->raw += o->velH << 8;
        if (wall(o)) o->velH = 0;
        o->velH -= 0x20;
        if (o->velH < 0) {
            o->velH = 0;
            o->timer = 0x78;
            o->state++;
            if (o->wac == 0xd) {
                o->w50 = 0xc;
                o->active = 1;
                o->w4e = 0;
                o->wac = 0x13;
                setAnim(o, D_8013FCBC[0]);
            }
        }
        break;
    case 4:
        AnimAdvance(o);
        if (--o->timer == -1) {
            o->timer = 0x80;
            o->state++;
            if (o->wac == 0x13) {
                o->w4e = 7;
                o->w50 = 0xe;
                o->wac = 0x14;
                o->anim = D_8013FCC0[0];
                AnimLoadDuration(o);
            }
        }
        applyFrameVelocityY(o);
        land(o);
        break;
    case 5:
        if (AnimAdvance(o)) {
            o->box0 = 0xc;
            o->box1 = 0x18;
            o->active = 1;
            o->b68 = 0;
            o->b04 = 1;
            o->step = 1;
            o->state = 0;
            o->b9c = 0;
        }
        applyFrameVelocityY(o);
        land(o);
        break;
    }
}
#else
#include "TOBJ.H"

extern char MOVE_TABLE_2[];
extern void *PURPLE_CRAWLER_ANIMS[];
extern void *D_8013FCBC[];
extern void *D_8013FCC0[];
extern short COLLISION_HIT_HEIGHT;
extern short COLLISION_HIT_SURFACE;
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern void applyAnimVelocityX(TObj *, unsigned short);
extern void applyFrameVelocityY(TObj *);
extern short probeWallAt(TObj *, short, short, int);
extern short probeCollisionAtDepthA(TObj *, short, short);
extern short TileCollideAt(TObj *, short, short);
extern void awardAPByArea(int, short, short, short);
extern void cloneItemPickupObject(TObj *);

/* Sets an animation of the object. */
static __inline__ void setAnim(TObj *o, void *a)
{
    o->anim = a;
    AnimLoadDuration(o);
}

/* Checks if there is a wall in front of the object. */
static __inline__ short wall(TObj *o)
{
    int f;
    short d;

    f = o->w7a & 1;
    if (f) d = -0x10;
    else d = 0x10;
    if (probeWallAt(o, o->h->p.whole + d, o->y.p.whole, f)) {
        o->wba = 0;
        return 1;
    }
    return 0;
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

/* The purple crawler is hit: jumps back, falls and drops its item, or is defeated. */
void purpleCrawlerHit(TObj *o)
{
    switch (o->state) {
    case 0:
        if (o->w98 == 0) {
            o->active = 2;
            o->step = 2;
            o->animFrame = o->w7a;
            awardAPByArea(0x1f4, o->a.p.whole, o->y.p.whole, o->b.p.whole);
            break;
        }
        o->b9c = 1;
        o->d8c = 0;
        o->velV = -0x400;
        o->movetab = MOVE_TABLE_2;
        o->animFrame = 1 - o->w7a;
        o->state++;
        if (o->wac == 0xd || o->wac == 0x13) o->wac = 0xf;
        else o->wac = 0xd;
        setAnim(o, PURPLE_CRAWLER_ANIMS[o->wac]);
        break;
    case 1:
        AnimAdvance(o);
        applyAnimVelocityX(o, o->w7a);
        wall(o);
        o->velV += 0x40;
        o->y.raw += o->velV << 8;
        if (probeCollisionAtDepthA(o, o->h->p.whole, o->y.p.whole - 0x10)) o->velV = 0;
        if (o->velV > 0) {
            o->b9c = 2;
            o->state++;
        }
        break;
    case 2:
        AnimAdvance(o);
        o->velV += 0x40;
        if (o->velV > 0x400) o->velV = 0x400;
        o->y.raw += o->velV << 8;
        applyAnimVelocityX(o, o->w7a);
        wall(o);
        if (land(o)) {
            o->velH = 0x180;
            o->state++;
        }
        break;
    case 3:
        applyFrameVelocityY(o);
        land(o);
        if (o->w7a & 1) o->h->raw -= o->velH << 8;
        else o->h->raw += o->velH << 8;
        if (wall(o)) o->velH = 0;
        o->velH -= 0x20;
        if (o->velH < 0) {
            o->velH = 0;
            o->timer = 0x78;
            o->state++;
            if (o->wac == 0xd) {
                o->w50 = 0xc;
                o->active = 1;
                o->w4e = 0;
                o->wac = 0x13;
                setAnim(o, D_8013FCBC[0]);
            } else {
                cloneItemPickupObject(o);
            }
        }
        break;
    case 4:
        AnimAdvance(o);
        if (--o->timer == -1) {
            o->timer = 0x80;
            o->state++;
            if (o->wac == 0x13) {
                o->w4e = 7;
                o->w50 = 0xe;
                o->wac = 0x14;
                o->anim = D_8013FCC0[0];
                AnimLoadDuration(o);
            }
        }
        applyFrameVelocityY(o);
        land(o);
        break;
    case 5:
        if (AnimAdvance(o)) {
            o->box0 = 0xc;
            o->box1 = 0x18;
            o->active = 1;
            o->b68 = 0;
            o->b04 = 1;
            o->step = 1;
            o->state = 0;
            o->b9c = 0;
        }
        applyFrameVelocityY(o);
        land(o);
        break;
    }
}
#endif
