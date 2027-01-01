// FUNC 80109e50 792 X000
// MATCHING 80109e50 792
// VERSION SLPM_80165 x00 800F9010 912
// VERSION SLPS_01144 x00 80109948 788
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x000 80109E50 (playerStepRiseToCeiling.c): the player animation change is inline (PAL calls
// PlayerSetAnimIfChanged); +0xa0 is not cleared.
#include "TOBJ.H"
extern TObj *PLAYER_EXT;
#define B(o, k) (*(unsigned char *)((char *)(o) + (k)))
#define S16(o, k) (*(short *)((char *)(o) + (k)))
extern void func_800EDA04(TObj *);
extern void AnimLoadDuration(TObj *);
#define PlayerSetAnimIfChanged(o, n) {                                          \
    TObj *p_ = PLAYER_EXT;                                          \
    p_->animTimer = (n);                                              \
    if (p_->animFrame != (n)) {                                       \
        func_800EDA04(o);                                             \
        AnimLoadDuration(o);                                             \
        PLAYER_EXT->animFrame = PLAYER_EXT->animTimer;            \
    }                                                                 \
}
extern void SfxPlay3(int, int);
extern void AnimAdvance(TObj *);
extern int ObjCheckHeadCollision(TObj *);
extern void SfxPlay2(int, int);
extern int probeFlaggedSegmentA(short, short, short);
extern unsigned short TICK_COUNT;

/* Step 0x15 of the player: starts when a lane shift ends against a surface flagged 1 (playerStepLaneShiftFall).
 * Rises until there is a ceiling that can be crossed, and then goes on to step 0x16. */
void playerStepRiseToCeiling(TObj *o)
{
    short v;
    short a;
    unsigned short hx;

    switch (o->state) {
    case 0:

        PlayerSetAnimIfChanged(o, 0x1b);
        o->wb6 = 0;
        S16(PLAYER_EXT, 2) = 0;
        B(o, 0xa2) = 3;
        B(o, 0xaa) = 1;
        o->wb0 = 0;
        o->wb2 = 0;
        o->velH = 0;
        o->velV = 0;
        o->d8c = 0;
        o->timer = 0xf;
        SfxPlay3(4, 0x7f);
        o->state++;
    case 1:
        AnimAdvance(o);
        if (--o->timer == 0) {
            o->timer = 8;
            PlayerSetAnimIfChanged(o, 0x17);
            o->state++;
        }
        break;
    case 2:
        if (ObjCheckHeadCollision(o) == 0) o->y.raw -= 0x18000;
        AnimAdvance(o);
        if ((TICK_COUNT & 0xf) == 0) SfxPlay2(0x1d, 0);
        v = o->y.p.whole - 8;
        hx = o->h->p.whole + 8;
        a = (short)(o->d->p.whole / 90) * 90;
        if ((probeFlaggedSegmentA(o->h->p.whole - 8, v, a) & 2) || (probeFlaggedSegmentA(hx, v, a) & 2)) {
            o->d->p.whole = (short)(o->d->p.whole / 90) * 90;
            o->b04 = 1;
            o->step = 0x16;
            o->state = 0;
        }
        break;
    case 3:
        AnimAdvance(o);
        o->y.raw += o->velY << 8;
        o->velY += 0x10;
        v = o->y.p.whole - 8;
        hx = o->h->p.whole + 8;
        a = (short)(o->d->p.whole / 90) * 90;
        if ((probeFlaggedSegmentA(o->h->p.whole - 8, v, a) & 2) || (probeFlaggedSegmentA(hx, v, a) & 2)) {
            o->d->p.whole = (short)(o->d->p.whole / 90) * 90;
            o->b04 = 1;
            o->step = 0x16;
            o->state = 0;
        }
        break;
    }
}
#elif defined(VERSION_SLPS_01144)
#include "TOBJ.H"
#define B(o, k) (*(unsigned char *)((char *)(o) + (k)))
#define S16(o, k) (*(short *)((char *)(o) + (k)))
extern void PlayerSetAnimIfChanged(TObj *, int);
extern void SfxPlay3(int, int);
extern void AnimAdvance(TObj *);
extern int ObjCheckHeadCollision(TObj *);
extern void SfxPlay2(int, int);
extern int probeFlaggedSegmentA(short, short, short);
extern TObj *PLAYER_EXT;
extern unsigned short TICK_COUNT;

/* Step 0x15 of the player: starts when a lane shift ends against a surface flagged 1 (playerStepLaneShiftFall).
 * Rises until there is a ceiling that can be crossed, and then goes on to step 0x16. */
void func_80109948(TObj *o)
{
    short v;
    short a;
    unsigned short hx;

    switch (o->state) {
    case 0:
        PlayerSetAnimIfChanged(o, 0x1b);
        o->wb6 = 0;
        S16(PLAYER_EXT, 2) = 0;
        B(o, 0xa2) = 3;
        B(o, 0xaa) = 1;
        o->wb0 = 0;
        o->wb2 = 0;
        o->velH = 0;
        o->velV = 0;
        o->d8c = 0;
        o->timer = 0xf;
        SfxPlay3(4, 0x7f);
        o->state++;
    case 1:
        AnimAdvance(o);
        if (--o->timer == 0) {
            o->timer = 8;
            PlayerSetAnimIfChanged(o, 0x17);
            o->state++;
        }
        break;
    case 2:
        if (ObjCheckHeadCollision(o) == 0) o->y.raw -= 0x18000;
        AnimAdvance(o);
        if ((TICK_COUNT & 0xf) == 0) SfxPlay2(0x1d, 0);
        v = o->y.p.whole - 8;
        hx = o->h->p.whole + 8;
        a = (short)(o->d->p.whole / 90) * 90;
        if ((probeFlaggedSegmentA(o->h->p.whole - 8, v, a) & 2) || (probeFlaggedSegmentA(hx, v, a) & 2)) {
            o->d->p.whole = (short)(o->d->p.whole / 90) * 90;
            o->b04 = 1;
            o->step = 0x16;
            o->state = 0;
        }
        break;
    case 3:
        AnimAdvance(o);
        o->y.raw += o->velY << 8;
        o->velY += 0x10;
        v = o->y.p.whole - 8;
        hx = o->h->p.whole + 8;
        a = (short)(o->d->p.whole / 90) * 90;
        if ((probeFlaggedSegmentA(o->h->p.whole - 8, v, a) & 2) || (probeFlaggedSegmentA(hx, v, a) & 2)) {
            o->d->p.whole = (short)(o->d->p.whole / 90) * 90;
            o->b04 = 1;
            o->step = 0x16;
            o->state = 0;
        }
        break;
    }
}
#else
#include "TOBJ.H"
#define B(o, k) (*(unsigned char *)((char *)(o) + (k)))
#define S16(o, k) (*(short *)((char *)(o) + (k)))
extern void PlayerSetAnimIfChanged(TObj *, int);
extern void SfxPlay3(int, int);
extern void AnimAdvance(TObj *);
extern int ObjCheckHeadCollision(TObj *);
extern void SfxPlay2(int, int);
extern int probeFlaggedSegmentA(short, short, short);
extern TObj *PLAYER_EXT;
extern unsigned short TICK_COUNT;

/* Step 0x15 of the player: starts when a lane shift ends against a surface flagged 1 (playerStepLaneShiftFall).
 * Rises until there is a ceiling that can be crossed, and then goes on to step 0x16. */
void playerStepRiseToCeiling(TObj *o)
{
    short v;
    short a;
    unsigned short hx;

    switch (o->state) {
    case 0:
        B(o, 0xa0) = 0;
        PlayerSetAnimIfChanged(o, 0x1b);
        o->wb6 = 0;
        S16(PLAYER_EXT, 2) = 0;
        B(o, 0xa2) = 3;
        B(o, 0xaa) = 1;
        o->wb0 = 0;
        o->wb2 = 0;
        o->velH = 0;
        o->velV = 0;
        o->d8c = 0;
        o->timer = 0xf;
        SfxPlay3(4, 0x7f);
        o->state++;
    case 1:
        AnimAdvance(o);
        if (--o->timer == 0) {
            o->timer = 8;
            PlayerSetAnimIfChanged(o, 0x17);
            o->state++;
        }
        break;
    case 2:
        if (ObjCheckHeadCollision(o) == 0) o->y.raw -= 0x18000;
        AnimAdvance(o);
        if ((TICK_COUNT & 0xf) == 0) SfxPlay2(0x1d, 0);
        v = o->y.p.whole - 8;
        hx = o->h->p.whole + 8;
        a = (short)(o->d->p.whole / 90) * 90;
        if ((probeFlaggedSegmentA(o->h->p.whole - 8, v, a) & 2) || (probeFlaggedSegmentA(hx, v, a) & 2)) {
            o->d->p.whole = (short)(o->d->p.whole / 90) * 90;
            o->b04 = 1;
            o->step = 0x16;
            o->state = 0;
        }
        break;
    case 3:
        AnimAdvance(o);
        o->y.raw += o->velY << 8;
        o->velY += 0x10;
        v = o->y.p.whole - 8;
        hx = o->h->p.whole + 8;
        a = (short)(o->d->p.whole / 90) * 90;
        if ((probeFlaggedSegmentA(o->h->p.whole - 8, v, a) & 2) || (probeFlaggedSegmentA(hx, v, a) & 2)) {
            o->d->p.whole = (short)(o->d->p.whole / 90) * 90;
            o->b04 = 1;
            o->step = 0x16;
            o->state = 0;
        }
        break;
    }
}
#endif
