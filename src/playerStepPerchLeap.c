// FUNC 800f7aac 1408 X000
// MATCHING 800f7aac 1408
// VERSION SLPS_01144 x00 800F773C 1408
// VERSION BETA_980203 x00 800FC0C4 1408
#if defined(VERSION_SLPS_01144)
// Japanese version of PAL x000 800F7AAC (playerStepPerchLeap.c): 97 -> 135.
#include "TOBJ.H"
extern TObj *PLAYER_EXT;
extern unsigned char SLOPE_TILT_TABLE[];
extern char PLAYER_HURT_ANIM[];
extern char PLAYER_IDLE_ANIM[];
extern int AnimAdvance(TObj *);
extern void AnimJump(TObj *, int);
extern void AnimLoadDuration(TObj *);
extern short probeSidesAndApplyTileResponse(TObj *, int, int);
extern void SfxPlay3(int, int);
extern void ObjSetAnimFromTable(TObj *);

#define U8F(o, n) (*(unsigned char *)((char *)(o) + (n)))

/* Sets an animation of the object. */
static __inline__ void setanim(TObj *o, unsigned short anim)
{
    TObj *p = PLAYER_EXT;
    p->animTimer = anim;
    if (p->animFrame != anim) {
        p->animTimer = anim;
        ObjSetAnimFromTable(o);
        AnimJump(o, 0);
        PLAYER_EXT->animFrame = PLAYER_EXT->animTimer;
    }
}

/* Step 11 of the player: gets ready on a perch and leaps with a spin. */
void playerStepPerchLeap(TObj *o)
{
    unsigned char b;
    short v;
    int k;

    switch (o->state) {
    case 0:
        o->d8c = 0;
        setanim(o, 9);
        (*(unsigned char*)&o->waa) = 0;
        o->wb6 = 0;
        (*(short*)&PLAYER_EXT->type) = 0;
        k = o->b9e;
        o->wb2 = 0;
        if (k == 0 || (k >= 3 && k != 11)) {
            Fix16 *h = o->h;
            int pv = h->p.whole;
            short d;
            if (o->animFrame & 1) d = pv + 8; else d = pv - 8;
            h->p.whole = d;
        }
        {
            int hw = o->h->p.whole;
            o->d34 = o->y.p.whole;
            o->state++;
            o->d30 = hw;
        }
    case 1:
        AnimAdvance(o);
        if (*(unsigned short *)o->anim == 0x87) {
            if (o->animFrame & 1)
                v = -0x1c0;
            else
                v = 0x1c0;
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
            if (o->d88 > 0x170)
                o->d88 = 0x170;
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
            if (o->animFrame & 1)
                v = -0x100;
            else
                v = 0x100;
            o->b9c = 2;
            o->velX = v;
            o->b9e = 0;
            o->state = 3;
        }
        break;
    case 3:
        if (o->animFrame & 1) {
            o->d88 += 0x20;
            if (o->d88 <= 0x160) goto skip;
            goto turn;
        } else {
            o->d88 -= 0x20;
            if (o->d88 < 0xa0) {
            turn:
                o->anim = PLAYER_HURT_ANIM;
                AnimJump(o, 3);
                o->d88 = 0x100;
                o->timer = 0xc;
                o->state++;
            }
        }
    skip:
        o->d8c = (*(unsigned char*)&o->d88);
        o->h->raw += o->velX << 8;
        o->y.raw += o->velY << 8;
        o->velY += 0x80;
        if (o->b69 || probeSidesAndApplyTileResponse(o, 0, 0)) {
            SfxPlay3(0x1c, 0x7f);
            o->b9c = 0;
            o->anim = PLAYER_HURT_ANIM;
            AnimJump(o, 4);
            o->d30 = 0;
            o->d34 = 0;
            o->d88 = 0;
            o->d8c = 0;
            (*(unsigned char*)&o->waa) = 0;
            o->state = 5;
        }
        break;
    case 4:
        if (o->animFrame & 1) {
            o->d88 += 0x10;
            if (o->d88 > 0x130)
                o->d88 = 0x130;
        } else {
            o->d88 -= 0x10;
            if (o->d88 < 0xd0)
                o->d88 = 0xd0;
        }
        o->d8c = (*(unsigned char*)&o->d88);
        o->h->raw += o->velX << 8;
        o->y.raw += o->velY << 8;
        o->velY += 0x80;
        if (o->velY > 0x680)
            o->velY = 0x680;
        if (o->b69 || probeSidesAndApplyTileResponse(o, 0, 0)) {
            SfxPlay3(0x1c, 0x7f);
            o->b9c = 0;
            (*(unsigned char*)&o->waa) = 0;
            o->anim = PLAYER_HURT_ANIM;
            AnimJump(o, 4);
            o->d88 = 0;
            b = SLOPE_TILT_TABLE[o->wb0];
            o->state++;
            o->d8c = b;
        } else if (--o->timer <= 0) {
            int d;
            (*(unsigned char*)&o->wac) = 1;
            o->timer = 10;
            o->d84 = 0;
            if (o->animFrame & 1)
                d = 0xf0;
            else
                d = 0x10;
            o->step = 2;
            o->d88 = d;
            o->d8c = 0;
            o->state = 3;
        }
        break;
    case 5:
        if (AnimAdvance(o)) {
            *(signed char *)&o->b0f = -8;
            (*(short*)&PLAYER_EXT->type) = 0;
            (*(unsigned char*)&o->waa) = 0;
            o->velX = 0;
            o->velY = 0;
            b = SLOPE_TILT_TABLE[o->wb0];
            o->anim = PLAYER_IDLE_ANIM;
            o->d8c = b;
            AnimLoadDuration(o);
            o->step = 0;
            o->state = 0;
        }
        break;
    }
}
#elif defined(VERSION_BETA_980203)
// Beta version of PAL x000 800F7AAC (playerStepPerchLeap.c): SLPS_01144 branch of src/playerStepPerchLeap.c [-O2 -G0] (tools/demo_sweep.py)
// Japanese version of PAL x000 800F7AAC (playerStepPerchLeap.c): 97 -> 135.
#include "TOBJ.H"
extern TObj *PLAYER_EXT;
extern unsigned char SLOPE_TILT_TABLE[];
extern char PLAYER_HURT_ANIM[];
extern char PLAYER_IDLE_ANIM[];
extern int AnimAdvance(TObj *);
extern void AnimJump(TObj *, int);
extern void AnimLoadDuration(TObj *);
extern short probeSidesAndApplyTileResponse(TObj *, int, int);
extern void SfxPlay3(int, int);
extern void ObjSetAnimFromTable(TObj *);

#define U8F(o, n) (*(unsigned char *)((char *)(o) + (n)))

/* Sets an animation of the object. */
static __inline__ void setanim(TObj *o, unsigned short anim)
{
    TObj *p = PLAYER_EXT;
    p->animTimer = anim;
    if (p->animFrame != anim) {
        p->animTimer = anim;
        ObjSetAnimFromTable(o);
        AnimJump(o, 0);
        PLAYER_EXT->animFrame = PLAYER_EXT->animTimer;
    }
}

/* Step 11 of the player: gets ready on a perch and leaps with a spin. */
void playerStepPerchLeap(TObj *o)
{
    unsigned char b;
    short v;
    int k;

    switch (o->state) {
    case 0:
        o->d8c = 0;
        setanim(o, 9);
        (*(unsigned char*)&o->waa) = 0;
        o->wb6 = 0;
        (*(short*)&PLAYER_EXT->type) = 0;
        k = o->b9e;
        o->wb2 = 0;
        if (k == 0 || (k >= 3 && k != 11)) {
            Fix16 *h = o->h;
            int pv = h->p.whole;
            short d;
            if (o->animFrame & 1) d = pv + 8; else d = pv - 8;
            h->p.whole = d;
        }
        {
            int hw = o->h->p.whole;
            o->d34 = o->y.p.whole;
            o->state++;
            o->d30 = hw;
        }
    case 1:
        AnimAdvance(o);
        if (*(unsigned short *)o->anim == 0x87) {
            if (o->animFrame & 1)
                v = -0x1c0;
            else
                v = 0x1c0;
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
            if (o->d88 > 0x170)
                o->d88 = 0x170;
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
            if (o->animFrame & 1)
                v = -0x100;
            else
                v = 0x100;
            o->b9c = 2;
            o->velX = v;
            o->b9e = 0;
            o->state = 3;
        }
        break;
    case 3:
        if (o->animFrame & 1) {
            o->d88 += 0x20;
            if (o->d88 <= 0x160) goto skip;
            goto turn;
        } else {
            o->d88 -= 0x20;
            if (o->d88 < 0xa0) {
            turn:
                o->anim = PLAYER_HURT_ANIM;
                AnimJump(o, 3);
                o->d88 = 0x100;
                o->timer = 0xc;
                o->state++;
            }
        }
    skip:
        o->d8c = (*(unsigned char*)&o->d88);
        o->h->raw += o->velX << 8;
        o->y.raw += o->velY << 8;
        o->velY += 0x80;
        if (o->b69 || probeSidesAndApplyTileResponse(o, 0, 0)) {
            SfxPlay3(0x1c, 0x7f);
            o->b9c = 0;
            o->anim = PLAYER_HURT_ANIM;
            AnimJump(o, 4);
            o->d30 = 0;
            o->d34 = 0;
            o->d88 = 0;
            o->d8c = 0;
            (*(unsigned char*)&o->waa) = 0;
            o->state = 5;
        }
        break;
    case 4:
        if (o->animFrame & 1) {
            o->d88 += 0x10;
            if (o->d88 > 0x130)
                o->d88 = 0x130;
        } else {
            o->d88 -= 0x10;
            if (o->d88 < 0xd0)
                o->d88 = 0xd0;
        }
        o->d8c = (*(unsigned char*)&o->d88);
        o->h->raw += o->velX << 8;
        o->y.raw += o->velY << 8;
        o->velY += 0x80;
        if (o->velY > 0x680)
            o->velY = 0x680;
        if (o->b69 || probeSidesAndApplyTileResponse(o, 0, 0)) {
            SfxPlay3(0x1c, 0x7f);
            o->b9c = 0;
            (*(unsigned char*)&o->waa) = 0;
            o->anim = PLAYER_HURT_ANIM;
            AnimJump(o, 4);
            o->d88 = 0;
            b = SLOPE_TILT_TABLE[o->wb0];
            o->state++;
            o->d8c = b;
        } else if (--o->timer <= 0) {
            int d;
            (*(unsigned char*)&o->wac) = 1;
            o->timer = 10;
            o->d84 = 0;
            if (o->animFrame & 1)
                d = 0xf0;
            else
                d = 0x10;
            o->step = 2;
            o->d88 = d;
            o->d8c = 0;
            o->state = 3;
        }
        break;
    case 5:
        if (AnimAdvance(o)) {
            *(signed char *)&o->b0f = -8;
            (*(short*)&PLAYER_EXT->type) = 0;
            (*(unsigned char*)&o->waa) = 0;
            o->velX = 0;
            o->velY = 0;
            b = SLOPE_TILT_TABLE[o->wb0];
            o->anim = PLAYER_IDLE_ANIM;
            o->d8c = b;
            AnimLoadDuration(o);
            o->step = 0;
            o->state = 0;
        }
        break;
    }
}
#else
#include "TOBJ.H"
extern TObj *PLAYER_EXT;
extern unsigned char SLOPE_TILT_TABLE[];
extern char PLAYER_HURT_ANIM[];
extern char PLAYER_IDLE_ANIM[];
extern int AnimAdvance(TObj *);
extern void AnimJump(TObj *, int);
extern void AnimLoadDuration(TObj *);
extern short probeSidesAndApplyTileResponse(TObj *, int, int);
extern void SfxPlay3(int, int);
extern void ObjSetAnimFromTable(TObj *);

#define U8F(o, n) (*(unsigned char *)((char *)(o) + (n)))

/* Sets an animation of the object. */
static __inline__ void setanim(TObj *o, unsigned short anim)
{
    TObj *p = PLAYER_EXT;
    p->animTimer = anim;
    if (p->animFrame != anim) {
        p->animTimer = anim;
        ObjSetAnimFromTable(o);
        AnimJump(o, 0);
        PLAYER_EXT->animFrame = PLAYER_EXT->animTimer;
    }
}

/* Step 11 of the player: gets ready on a perch and leaps with a spin. */
void playerStepPerchLeap(TObj *o)
{
    unsigned char b;
    short v;
    int k;

    switch (o->state) {
    case 0:
        o->d8c = 0;
        setanim(o, 9);
        (*(unsigned char*)&o->waa) = 0;
        o->wb6 = 0;
        (*(short*)&PLAYER_EXT->type) = 0;
        k = o->b9e;
        o->wb2 = 0;
        if (k == 0 || (k >= 3 && k != 11)) {
            Fix16 *h = o->h;
            int pv = h->p.whole;
            short d;
            if (o->animFrame & 1) d = pv + 8; else d = pv - 8;
            h->p.whole = d;
        }
        {
            int hw = o->h->p.whole;
            o->d34 = o->y.p.whole;
            o->state++;
            o->d30 = hw;
        }
    case 1:
        AnimAdvance(o);
        if (*(unsigned short *)o->anim == 0x61) {
            if (o->animFrame & 1)
                v = -0x1c0;
            else
                v = 0x1c0;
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
            if (o->d88 > 0x170)
                o->d88 = 0x170;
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
            if (o->animFrame & 1)
                v = -0x100;
            else
                v = 0x100;
            o->b9c = 2;
            o->velX = v;
            o->b9e = 0;
            o->state = 3;
        }
        break;
    case 3:
        if (o->animFrame & 1) {
            o->d88 += 0x20;
            if (o->d88 <= 0x160) goto skip;
            goto turn;
        } else {
            o->d88 -= 0x20;
            if (o->d88 < 0xa0) {
            turn:
                o->anim = PLAYER_HURT_ANIM;
                AnimJump(o, 3);
                o->d88 = 0x100;
                o->timer = 0xc;
                o->state++;
            }
        }
    skip:
        o->d8c = (*(unsigned char*)&o->d88);
        o->h->raw += o->velX << 8;
        o->y.raw += o->velY << 8;
        o->velY += 0x80;
        if (o->b69 || probeSidesAndApplyTileResponse(o, 0, 0)) {
            SfxPlay3(0x1c, 0x7f);
            o->b9c = 0;
            o->anim = PLAYER_HURT_ANIM;
            AnimJump(o, 4);
            o->d30 = 0;
            o->d34 = 0;
            o->d88 = 0;
            o->d8c = 0;
            (*(unsigned char*)&o->waa) = 0;
            o->state = 5;
        }
        break;
    case 4:
        if (o->animFrame & 1) {
            o->d88 += 0x10;
            if (o->d88 > 0x130)
                o->d88 = 0x130;
        } else {
            o->d88 -= 0x10;
            if (o->d88 < 0xd0)
                o->d88 = 0xd0;
        }
        o->d8c = (*(unsigned char*)&o->d88);
        o->h->raw += o->velX << 8;
        o->y.raw += o->velY << 8;
        o->velY += 0x80;
        if (o->velY > 0x680)
            o->velY = 0x680;
        if (o->b69 || probeSidesAndApplyTileResponse(o, 0, 0)) {
            SfxPlay3(0x1c, 0x7f);
            o->b9c = 0;
            (*(unsigned char*)&o->waa) = 0;
            o->anim = PLAYER_HURT_ANIM;
            AnimJump(o, 4);
            o->d88 = 0;
            b = SLOPE_TILT_TABLE[o->wb0];
            o->state++;
            o->d8c = b;
        } else if (--o->timer <= 0) {
            int d;
            (*(unsigned char*)&o->wac) = 1;
            o->timer = 10;
            o->d84 = 0;
            if (o->animFrame & 1)
                d = 0xf0;
            else
                d = 0x10;
            o->step = 2;
            o->d88 = d;
            o->d8c = 0;
            o->state = 3;
        }
        break;
    case 5:
        if (AnimAdvance(o)) {
            *(signed char *)&o->b0f = -8;
            (*(short*)&PLAYER_EXT->type) = 0;
            (*(unsigned char*)&o->waa) = 0;
            o->velX = 0;
            o->velY = 0;
            b = SLOPE_TILT_TABLE[o->wb0];
            o->anim = PLAYER_IDLE_ANIM;
            o->d8c = b;
            AnimLoadDuration(o);
            o->step = 0;
            o->state = 0;
        }
        break;
    }
}
#endif
