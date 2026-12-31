// FUNC 8012eb2c 1040 X003
// MATCHING 8012eb2c 1040
// VERSION SLPS_01144 x03 8012DD08 1020
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"
extern short NEG_SIN_TABLE[];
extern char D_80077CE8[];
extern void *D_8013A6B4[];
extern void *D_8013A6B8[];
extern void *D_8013A6BC[];
extern int AnimAdvance(TObj *);
extern void applyAnimVelocityX(TObj *, unsigned short);
extern void AnimLoadDuration(TObj *);
extern short probeWallAt(TObj *, short, short, short);
extern short probeCollisionAtDepthA(TObj *, short, short);
extern short TileCollideAt(TObj *, short, short);
extern void cloneItemPickupObject(TObj *);

/* Checks if the object has reached the ground. */
static __inline__ int hit(TObj *o)
{
    if (o->b69 == 1) {
        o->b69 = 0;
        return 1;
    }
    if (TileCollideAt(o, o->h->p.whole, o->y.p.whole + 0x10)) {
        o->b69 = 0;
        return 1;
    }
    return 0;
}

/* The winged pig is hit: is pushed back and drops its item. */
void func_8012DD08(TObj *o)
{
    int t;
    int k;

    switch (o->state) {
    case 0:
        o->velV = -0x400;
        o->movetab = D_80077CE8;
        o->b9c = 1;
        o->d8c = 0;
        o->wac = 7;
        o->animFrame = 1 - o->w7a;
        o->state++;
        o->anim = D_8013A6B4[0];
        AnimLoadDuration(o);
        break;
    case 1:
        AnimAdvance(o);
        applyAnimVelocityX(o, o->w7a);
        k = 0x10;
        if (o->w7a & 1) k = -0x10;
        probeWallAt(o, o->h->p.whole + k, o->y.p.whole, o->w7a);
        o->velV += 0x40;
        o->y.raw += o->velV << 8;
        if (o->velV > 0 || probeCollisionAtDepthA(o, o->h->p.whole, o->y.p.whole - 0x10)) {
            o->velV = 0;
            o->b9c = 2;
            o->b69 = 0;
            o->state++;
        }
        break;
    case 2:
        AnimAdvance(o);
        applyAnimVelocityX(o, o->w7a);
        k = 0x10;
        if (o->w7a & 1) k = -0x10;
        probeWallAt(o, o->h->p.whole + k, o->y.p.whole, o->w7a);
        o->velV += 0x40;
        o->y.raw += o->velV << 8;
        t = hit(o);
        if (t || o->velV > 0x580) {
            o->b9c = 0;
            o->state++;
        }
        break;
    case 3:
        o->timer = 0x40;
        o->wac = 8;
        o->state++;
        o->anim = D_8013A6B8[0];
        AnimLoadDuration(o);
        break;
    case 4:
        AnimAdvance(o);
        o->y.raw -= 0x8000;
        if (probeCollisionAtDepthA(o, o->h->p.whole, o->y.p.whole - 0x10) || --o->timer == -1) {
            o->timer = 300;
            o->state++;
        }
        break;
    case 5:
        o->ba7 += 2;
        o->y.raw += (short)(NEG_SIN_TABLE[o->ba7] << 2);
        AnimAdvance(o);
        if (--o->timer == -1) {
            o->timer = 0x3c;
            o->wac = 9;
            o->state++;
            o->anim = D_8013A6BC[0];
            AnimLoadDuration(o);
        }
        break;
    case 6:
        o->ba7 += 2;
        o->y.raw += (short)(NEG_SIN_TABLE[o->ba7] << 2);
        AnimAdvance(o);
        if (--o->timer == -1) {
            o->active = 1;
            o->b04 = 1;
            o->step = 1;
            o->state = 0;
            o->substep = 0;
        }
        break;
    }
}
#else
#include "TOBJ.H"
extern short NEG_SIN_TABLE[];
extern char D_80077CE8[];
extern void *D_8013A6B4[];
extern void *D_8013A6B8[];
extern void *D_8013A6BC[];
extern int AnimAdvance(TObj *);
extern void applyAnimVelocityX(TObj *, unsigned short);
extern void AnimLoadDuration(TObj *);
extern short probeWallAt(TObj *, short, short, short);
extern short probeCollisionAtDepthA(TObj *, short, short);
extern short TileCollideAt(TObj *, short, short);
extern void cloneItemPickupObject(TObj *);

/* Checks if the object has reached the ground. */
static __inline__ int hit(TObj *o)
{
    if (o->b69 == 1) {
        o->b69 = 0;
        return 1;
    }
    if (TileCollideAt(o, o->h->p.whole, o->y.p.whole + 0x10)) {
        o->b69 = 0;
        return 1;
    }
    return 0;
}

/* The winged pig is hit: is pushed back and drops its item. */
void wingedForkPigHit(TObj *o)
{
    int k;

    switch (o->state) {
    case 0:
        o->velV = -0x400;
        o->movetab = D_80077CE8;
        o->b9c = 1;
        o->d8c = 0;
        o->wac = 7;
        o->animFrame = 1 - o->w7a;
        o->state++;
        o->anim = D_8013A6B4[0];
        AnimLoadDuration(o);
        break;
    case 1:
        AnimAdvance(o);
        applyAnimVelocityX(o, o->w7a);
        k = 0xe;
        if (o->w7a & 1) k = -0xe;
        probeWallAt(o, o->h->p.whole + k, o->y.p.whole, o->w7a);
        o->velV += 0x40;
        o->y.raw += o->velV << 8;
        if (o->velV > 0 || probeCollisionAtDepthA(o, o->h->p.whole, o->y.p.whole - 0x10)) {
            o->velV = 0;
            o->b9c = 2;
            o->b69 = 0;
            o->state++;
        }
        break;
    case 2:
        AnimAdvance(o);
        applyAnimVelocityX(o, o->w7a);
        k = 0xe;
        if (o->w7a & 1) k = -0xe;
        probeWallAt(o, o->h->p.whole + k, o->y.p.whole, o->w7a);
        o->velV += 0x40;
        o->y.raw += o->velV << 8;
        if (hit(o) || o->velV > 0x580) {
            o->b9c = 0;
            o->state++;
            cloneItemPickupObject(o);
        }
        break;
    case 3:
        o->timer = 0x40;
        o->wac = 8;
        o->state++;
        o->anim = D_8013A6B8[0];
        AnimLoadDuration(o);
        break;
    case 4:
        AnimAdvance(o);
        o->y.raw -= 0x8000;
        if (probeCollisionAtDepthA(o, o->h->p.whole, o->y.p.whole - 0x10) || --o->timer == -1) {
            o->timer = 300;
            o->state++;
        }
        break;
    case 5:
        o->ba7 += 2;
        o->y.raw += (short)(NEG_SIN_TABLE[o->ba7] << 2);
        AnimAdvance(o);
        if (--o->timer == -1) {
            o->timer = 0x3c;
            o->wac = 9;
            o->state++;
            o->anim = D_8013A6BC[0];
            AnimLoadDuration(o);
        }
        break;
    case 6:
        o->ba7 += 2;
        o->y.raw += (short)(NEG_SIN_TABLE[o->ba7] << 2);
        AnimAdvance(o);
        if (--o->timer == -1) {
            o->active = 1;
            o->b04 = 1;
            o->step = 1;
            o->state = 0;
            o->substep = 0;
        }
        break;
    }
}
#endif
