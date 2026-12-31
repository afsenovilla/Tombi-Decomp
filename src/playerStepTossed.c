// FUNC 800f8130 1328 X000
// MATCHING 800f8130 1328
// VERSION SLPM_80165 x00 800F4A54 1276
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x000 800F8130 (playerStepTossed.c): jump speed -0x2c0 (PAL -0x300), angle +0x8c reset to 0 instead
// of a per-object table value.
#include "TOBJ.H"
typedef struct {
    char pad0[2];
    short w02;
    char pad4[0x2c - 4];
    unsigned short w2c;
    unsigned short w2e;
} G330;
extern G330 *PLAYER_EXT;
extern unsigned char SLOPE_TILT_TABLE[];
extern char PLAYER_HURT_ANIM[];
extern char PLAYER_IDLE_ANIM[];
extern int AnimAdvance(TObj *);
extern void AnimJump(TObj *, int);
extern void AnimLoadDuration(TObj *);
extern short probeSidesAndApplyTileResponse(TObj *, int, int);
extern void SfxPlay3(int, int);

#define ADJ(a, b) { Fix16 *h = o->h; int pv = h->p.whole; short d; if (o->animFrame & 1) d = pv + (a); else d = pv + (b); h->p.whole = d; }
#define U8F(o, n) (*(unsigned char *)((char *)(o) + (n)))

/* Forced step of the player: is thrown through the air and lands. */
void playerStepTossed(TObj *o)
{
    unsigned char b;

    switch (o->state) {
    case 0:
        o->d8c = 0;
        PLAYER_EXT->w2c = 9;
        o->wb6 = 0;
        PLAYER_EXT->w02 = 0;
        o->wb2 = 0;
        ADJ(8, -8);
        o->d30 = o->h->p.whole;
        o->d34 = o->y.p.whole;
        o->state++;
    case 1:
        AnimAdvance(o);
        if (*(unsigned short *)o->anim == 0x87) {
            short v;
            if (o->animFrame & 1)
                v = -0x200;
            else
                v = 0x200;
            o->velY = -0x2c0;
            o->d88 = 0x100;
            o->velX = v;
            o->state = 2;
        } else {
            o->h->p.whole = o->d30;
            o->y.p.whole = ((unsigned short *)o->anim)[2] + o->d34;
        }
        break;
    case 2:
        if (o->animFrame & 1) {
            o->d88 += 0x10;
            if (o->d88 > 0x150)
                o->d88 = 0x150;
        } else {
            o->d88 -= 0x10;
            if (o->d88 < 0xb0)
                o->d88 = 0xb0;
        }
        o->d8c = (*(unsigned char*)&o->d88);
        o->h->raw += o->velX << 8;
        o->y.raw += o->velY << 8;
        o->velY += 0x80;
        if (o->velY > 0) {
            o->b9c = 2;
            o->b9e = 0;
            o->state = 3;
        }
        break;
    case 3:
        if (o->animFrame & 1) {
            o->d88 += 0x20;
            if (o->d88 > 0x160) {
                o->anim = PLAYER_HURT_ANIM;
                AnimJump(o, 0);
                o->d88 = 0x100;
                o->state++;
            }
        } else {
            o->d88 -= 0x20;
            if (o->d88 < 0xa0) {
                o->anim = PLAYER_HURT_ANIM;
                AnimJump(o, 0);
                o->d88 = 0x100;
                o->state++;
            }
        }
        o->d8c = (*(unsigned char*)&o->d88);
        o->h->raw += o->velX << 8;
        o->y.raw += o->velY << 8;
        o->velY += 0x80;
        if (o->b69 || probeSidesAndApplyTileResponse(o, 0, 0)) {
            SfxPlay3(0x1c, 0x7f);
            o->b9c = 0;
            (*(unsigned char*)&o->waa) = 0;
            o->anim = PLAYER_HURT_ANIM;
            AnimJump(o, 1);
            o->d88 = 0;
            o->d8c = 0;
            o->state = 5;
        }
        break;
    case 4:
        if (o->animFrame & 1) {
            o->d88 += 0x10;
            if (o->d88 > 0x120)
                o->d88 = 0x120;
        } else {
            o->d88 -= 0x10;
            if (o->d88 < 0xe0)
                o->d88 = 0xe0;
        }
        o->d8c = (*(unsigned char*)&o->d88);
        o->h->raw += o->velX << 8;
        o->y.raw += o->velY << 8;
        o->velY += 0x80;
        if (o->b69) {
            SfxPlay3(0x1c, 0x7f);
            o->b9c = 0;
            (*(unsigned char*)&o->waa) = 0;
            o->anim = PLAYER_HURT_ANIM;
            AnimJump(o, 1);
            ADJ(-12, 12);
        } else {
            if (!probeSidesAndApplyTileResponse(o, 0, 0))
                break;
            SfxPlay3(0x1c, 0x7f);
            o->b9c = 0;
            (*(unsigned char*)&o->waa) = 0;
            o->anim = PLAYER_HURT_ANIM;
            AnimJump(o, 1);
            ADJ(-12, 12);
        }
        o->d88 = 0;
        {
            o->state++;
            o->d8c = 0;
        }
        break;
    case 5:
        if (AnimAdvance(o)) {
            *(signed char *)&o->b0f = -8;
            PLAYER_EXT->w02 = 0;
            o->b9e = 0;
            (*(unsigned char*)&o->waa) = 0;
            o->velX = 0;
            o->velY = 0;
            o->animFrame = 0;
            o->timer = 0x46;
            ADJ(10, -10);
            o->anim = PLAYER_IDLE_ANIM;
            AnimLoadDuration(o);
            o->b04 = 5;
            o->step = 1;
            o->state = 0;
        }
        break;
    }
}
#else
#include "TOBJ.H"
typedef struct {
    char pad0[2];
    short w02;
    char pad4[0x2c - 4];
    unsigned short w2c;
    unsigned short w2e;
} G330;
extern G330 *PLAYER_EXT;
extern unsigned char SLOPE_TILT_TABLE[];
extern char PLAYER_HURT_ANIM[];
extern char PLAYER_IDLE_ANIM[];
extern int AnimAdvance(TObj *);
extern void AnimJump(TObj *, int);
extern void AnimLoadDuration(TObj *);
extern short probeSidesAndApplyTileResponse(TObj *, int, int);
extern void SfxPlay3(int, int);

#define ADJ(a, b) { Fix16 *h = o->h; int pv = h->p.whole; short d; if (o->animFrame & 1) d = pv + (a); else d = pv + (b); h->p.whole = d; }
#define U8F(o, n) (*(unsigned char *)((char *)(o) + (n)))

/* Forced step of the player: is thrown through the air and lands. */
void playerStepTossed(TObj *o)
{
    unsigned char b;

    switch (o->state) {
    case 0:
        o->d8c = 0;
        PLAYER_EXT->w2c = 9;
        o->wb6 = 0;
        PLAYER_EXT->w02 = 0;
        o->wb2 = 0;
        ADJ(8, -8);
        o->d30 = o->h->p.whole;
        o->d34 = o->y.p.whole;
        o->state++;
    case 1:
        AnimAdvance(o);
        if (*(unsigned short *)o->anim == 0x87) {
            short v;
            if (o->animFrame & 1)
                v = -0x200;
            else
                v = 0x200;
            o->velY = -0x300;
            o->d88 = 0x100;
            o->velX = v;
            o->b9e = 0;
            o->state = 2;
        } else {
            o->h->p.whole = o->d30;
            o->y.p.whole = ((unsigned short *)o->anim)[2] + o->d34;
        }
        break;
    case 2:
        if (o->animFrame & 1) {
            o->d88 += 0x10;
            if (o->d88 > 0x150)
                o->d88 = 0x150;
        } else {
            o->d88 -= 0x10;
            if (o->d88 < 0xb0)
                o->d88 = 0xb0;
        }
        o->d8c = (*(unsigned char*)&o->d88);
        o->h->raw += o->velX << 8;
        o->y.raw += o->velY << 8;
        o->velY += 0x80;
        if (o->velY > 0) {
            o->b9c = 2;
            o->b9e = 0;
            o->state = 3;
        }
        break;
    case 3:
        if (o->animFrame & 1) {
            o->d88 += 0x20;
            if (o->d88 > 0x160) {
                o->anim = PLAYER_HURT_ANIM;
                AnimJump(o, 0);
                o->d88 = 0x100;
                o->state++;
            }
        } else {
            o->d88 -= 0x20;
            if (o->d88 < 0xa0) {
                o->anim = PLAYER_HURT_ANIM;
                AnimJump(o, 0);
                o->d88 = 0x100;
                o->state++;
            }
        }
        o->d8c = (*(unsigned char*)&o->d88);
        o->h->raw += o->velX << 8;
        o->y.raw += o->velY << 8;
        o->velY += 0x80;
        if (o->b69 || probeSidesAndApplyTileResponse(o, 0, 0)) {
            SfxPlay3(0x1c, 0x7f);
            o->b9c = 0;
            (*(unsigned char*)&o->waa) = 0;
            o->anim = PLAYER_HURT_ANIM;
            AnimJump(o, 1);
            o->d88 = 0;
            b = SLOPE_TILT_TABLE[o->wb0];
            o->state = 5;
            o->d8c = b;
        }
        break;
    case 4:
        if (o->animFrame & 1) {
            o->d88 += 0x10;
            if (o->d88 > 0x120)
                o->d88 = 0x120;
        } else {
            o->d88 -= 0x10;
            if (o->d88 < 0xe0)
                o->d88 = 0xe0;
        }
        o->d8c = (*(unsigned char*)&o->d88);
        o->h->raw += o->velX << 8;
        o->y.raw += o->velY << 8;
        o->velY += 0x80;
        if (o->b69) {
            SfxPlay3(0x1c, 0x7f);
            o->b9c = 0;
            (*(unsigned char*)&o->waa) = 0;
            o->anim = PLAYER_HURT_ANIM;
            AnimJump(o, 1);
            ADJ(-12, 12);
        } else {
            if (!probeSidesAndApplyTileResponse(o, 0, 0))
                break;
            SfxPlay3(0x1c, 0x7f);
            o->b9c = 0;
            (*(unsigned char*)&o->waa) = 0;
            o->anim = PLAYER_HURT_ANIM;
            AnimJump(o, 1);
            ADJ(-12, 12);
        }
        o->d88 = 0;
        {
            unsigned char c = SLOPE_TILT_TABLE[o->wb0];
            o->state++;
            o->d8c = c;
        }
        break;
    case 5:
        if (AnimAdvance(o)) {
            *(signed char *)&o->b0f = -8;
            PLAYER_EXT->w02 = 0;
            o->b9e = 0;
            (*(unsigned char*)&o->waa) = 0;
            o->velX = 0;
            o->velY = 0;
            o->animFrame = 0;
            o->timer = 0x46;
            o->d8c = SLOPE_TILT_TABLE[o->wb0];
            ADJ(10, -10);
            o->anim = PLAYER_IDLE_ANIM;
            AnimLoadDuration(o);
            o->b04 = 5;
            o->step = 1;
            o->state = 0;
        }
        break;
    }
}
#endif
