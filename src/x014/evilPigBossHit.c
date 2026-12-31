// FUNC 8011e76c 924 X014
// MATCHING 8011e76c 924
// VERSION SLPS_01144 x14 8011BAB0 1024
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"
extern char MOVE_TABLE_1[];
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern void applyAnimVelocityX(TObj *, unsigned short);
extern int evilPigBossCheckWall(TObj *);
extern int evilPigBossCheckLanded(TObj *);
extern void spawnEvilPigHitStars(TObj *);

#define TBL(o) (*(void ***)&(o)->wa8)
/* Sets an animation of the object. */
static __inline__ void SetAnim(TObj *o, int k)
{
    unsigned char *p;
    p = (unsigned char *)o->d90;
    p += k * 4;
    o->box0 = *p;
    p++;
    o->box1 = *p;
    p++;
    o->box2 = *p;
    p++;
    o->box3 = *p;
    o->wac = k;
    o->anim = TBL(o)[k];
    AnimLoadDuration(o);
}

/* The Evil Pig is hit: jumps back and falls, with stars. */
void func_8011BAB0(TObj *o)
{
    switch (o->state) {
    case 0:
        o->velV = -0x400;
        o->movetab = MOVE_TABLE_1;
        o->b68 = 0;
        o->d8c = 0;
        o->b9c = 1;
        o->state++;
        SetAnim(o, 16);
        break;
    case 1:
        AnimAdvance(o);
        applyAnimVelocityX(o, o->w7a);
        evilPigBossCheckWall(o);
        o->velV += 0x30;
        o->y.raw += o->velV << 8;
        if (o->velV > 0) {
            o->b69 = 0;
            o->b9c = 2;
            o->state++;
        }
        break;
    case 2:
        AnimAdvance(o);
        o->velV += 0x30;
        if (o->velV > 0x400)
            o->velV = 0x400;
        o->y.raw += o->velV << 8;
        applyAnimVelocityX(o, o->w7a);
        evilPigBossCheckWall(o);
        if (evilPigBossCheckLanded(o)) {
            o->b9c = 1;
            o->velV = -0x200;
            o->velH = 0x180;
            o->state++;
            SetAnim(o, 15);
        }
        break;
    case 3:
        if (o->w7a & 1) {
            o->h->raw -= o->velH << 8;
            o->d8c = (o->d8c + 0x14) & 0xff;
        } else {
            o->h->raw += o->velH << 8;
            o->d8c = (o->d8c - 0x14) & 0xff;
        }
        if (evilPigBossCheckWall(o))
            o->velH = 0;
        o->velV += 0x20;
        if (o->velV > 0x400)
            o->velV = 0x400;
        o->y.raw += o->velV << 8;
        if (o->velV > 0) {
            o->b9c = 2;
            if (evilPigBossCheckLanded(o)) {
                o->timer = 0xf0;
                o->b9c = 0;
                o->d8c = 0;
                o->velH = 0;
                o->animFrame &= 1;
                o->state++;
                SetAnim(o, 13);
            }
        }
        break;
    case 4:
        AnimAdvance(o);
        if (--o->timer == -1) {
            o->state++;
            SetAnim(o, 14);
        }
        break;
    case 5:
        if (AnimAdvance(o)) {
            o->b68 = 0;
            o->active = 1;
            o->b04 = 1;
            o->step = 0;
            o->state = 0;
            o->substep = 0;
            o->d8c = 0;
        }
        break;
    }
}
#else
#include "TOBJ.H"
extern char MOVE_TABLE_1[];
extern void AnimLoadDuration(TObj *);
extern void AnimAdvance(TObj *);
extern void applyAnimVelocityX(TObj *, unsigned short);
extern int evilPigBossCheckWall(TObj *);
extern int evilPigBossCheckLanded(TObj *);
extern void spawnEvilPigHitStars(TObj *);

#define TBL(o) (*(void ***)&(o)->wa8)
/* Sets an animation of the object. */
static __inline__ void SetAnim(TObj *o, int k)
{
    unsigned char *p;
    p = (unsigned char *)o->d90;
    p += k * 4;
    o->box0 = *p;
    p++;
    o->box1 = *p;
    p++;
    o->box2 = *p;
    p++;
    o->box3 = *p;
    o->wac = k;
    o->anim = TBL(o)[k];
    AnimLoadDuration(o);
}

/* The Evil Pig is hit: jumps back and falls, with stars. */
void evilPigBossHit(TObj *o)
{
    switch (o->state) {
    case 0:
        o->velV = -0x400;
        o->movetab = MOVE_TABLE_1;
        o->b68 = 0;
        o->d8c = 0;
        o->b9c = 1;
        o->state++;
        SetAnim(o, 16);
        break;
    case 1:
        AnimAdvance(o);
        applyAnimVelocityX(o, o->w7a);
        evilPigBossCheckWall(o);
        o->velV += 0x30;
        o->y.raw += o->velV << 8;
        if (o->velV > 0) {
            o->b69 = 0;
            o->b9c = 2;
            o->state++;
        }
        break;
    case 2:
        AnimAdvance(o);
        o->velV += 0x30;
        if (o->velV > 0x400)
            o->velV = 0x400;
        o->y.raw += o->velV << 8;
        applyAnimVelocityX(o, o->w7a);
        evilPigBossCheckWall(o);
        if (evilPigBossCheckLanded(o)) {
            o->b9c = 1;
            o->velV = -0x200;
            o->velH = 0x180;
            o->state++;
            SetAnim(o, 15);
        }
        break;
    case 3:
        if (o->w7a & 1) {
            o->h->raw -= o->velH << 8;
            o->d8c = (o->d8c + 0x14) & 0xff;
        } else {
            o->h->raw += o->velH << 8;
            o->d8c = (o->d8c - 0x14) & 0xff;
        }
        if (evilPigBossCheckWall(o))
            o->velH = 0;
        o->velV += 0x20;
        if (o->velV > 0x400)
            o->velV = 0x400;
        o->y.raw += o->velV << 8;
        if (o->velV > 0) {
            o->b9c = 2;
            if (evilPigBossCheckLanded(o)) {
                o->timer = 0xf0;
                o->b9c = 0;
                o->d8c = 0;
                o->velH = 0;
                o->animFrame &= 1;
                o->state++;
                SetAnim(o, 13);
                spawnEvilPigHitStars(o);
            }
        }
        break;
    case 4:
        AnimAdvance(o);
        if (--o->timer == -1) {
            o->step = 2;
            o->state = 0;
            o->substep = 0;
        }
        break;
    }
}
#endif
