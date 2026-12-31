// FUNC 80104454 580 X000
// MATCHING 80104454 580
// VERSION SLPM_80165 x00 800FD890 724
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x000 80104454 (playerBiteHoldType18.c): player animation change inline (PAL calls
// PlayerSetAnimIfChanged). Also calls spawnItemNotification(1, 6) on landing.
typedef struct { char p_[0x2c]; unsigned short animTimer, animFrame; } AnimP_;
extern AnimP_ *D_8009C330_anim;
extern extern void spawnItemNotification(int, int);
void func_800EDA04(void *);
extern void AnimLoadDuration(void *);
#define PlayerSetAnimIfChanged(o, n) {                                                   \
    AnimP_ *p_ = D_8009C330_anim;                                     \
    p_->animTimer = (n);                                              \
    if (p_->animFrame != (n)) {                                       \
        func_800EDA04(o);                                             \
        AnimLoadDuration(o);                                             \
        D_8009C330_anim->animFrame = D_8009C330_anim->animTimer;      \
    }                                                                 \
}
typedef struct { int raw; } H0;
typedef struct { short s0, s2; } H;
typedef struct O {
    char p0[6]; unsigned char b6; char p1[0x12 - 7]; short x12; char p2[2]; short y16; char p3[2]; short z1a;
    char p4a[4]; short s20; char p4[0x40 - 0x22]; H *h; char p5[0x70 - 0x44]; short s70; char p6[0x7c - 0x72]; short vx, vy;
    char p7[0x9c - 0x80]; unsigned char b9c; char p8[0xac - 0x9d]; unsigned char bac;
} O;
extern O *BITTEN_OBJECT;
extern void playerAirAccelerateX(void);
extern void ObjAddVelY7E(O *);
extern void spawnImpactEffect(int, int, int, int);
extern void playSFX(int);

/* The player holds on to a bitten object of type 0x18. */
void playerBiteHoldType18(O *o)
{
    short flag;
    if (o->b6 != 1) return;
    o->s20++;
    playerAirAccelerateX();
    *(int *)o->h += o->vx << 8;
    o->vy += 8;
    if (o->vy > 0x680) o->vy = 0x680;
    if (o->vy < -0x680) o->vy = -0x680;
    ObjAddVelY7E(o);
    flag = 0;
    o->y16 += 8;
    if (o->y16 + BITTEN_OBJECT->s70 >= BITTEN_OBJECT->y16) {
        o->y16 = BITTEN_OBJECT->y16 - BITTEN_OBJECT->s70;
        flag = 1;
    }
    if (o->vx < 0) {
        o->h->s2 -= 8;
        if (o->h->s2 <= BITTEN_OBJECT->h->s2) {
            o->h->s2 = BITTEN_OBJECT->h->s2;
            if (flag) {
                o->s20 = 0;
                spawnItemNotification(1, 6);
                playSFX(9);
                PlayerSetAnimIfChanged(o, 0xd);
                spawnImpactEffect(2, o->x12, o->y16, o->z1a);
                o->b6++;
            }
        }
    } else {
        o->y16 += 8;
        if (o->y16 + BITTEN_OBJECT->s70 >= BITTEN_OBJECT->y16) {
            o->y16 = BITTEN_OBJECT->y16 - BITTEN_OBJECT->s70;
            flag++;
        }
        o->h->s2 += 8;
        if (o->h->s2 >= BITTEN_OBJECT->h->s2) {
            o->h->s2 = BITTEN_OBJECT->h->s2;
            if (flag) {
                o->s20 = 0;
                spawnItemNotification(1, 6);
                playSFX(9);
                PlayerSetAnimIfChanged(o, 0xd);
                spawnImpactEffect(2, o->x12, o->y16, o->z1a);
                o->b6++;
            }
        }
    }
    if (o->s20 > 10) {
        o->s20 = 0;
        spawnItemNotification(1, 6);
        playSFX(9);
        PlayerSetAnimIfChanged(o, 0xd);
        spawnImpactEffect(2, o->x12, o->y16, o->z1a);
        o->b6++;
    }
}
#else
typedef struct { int raw; } H0;
typedef struct { short s0, s2; } H;
typedef struct O {
    char p0[6]; unsigned char b6; char p1[0x12 - 7]; short x12; char p2[2]; short y16; char p3[2]; short z1a;
    char p4a[4]; short s20; char p4[0x40 - 0x22]; H *h; char p5[0x70 - 0x44]; short s70; char p6[0x7c - 0x72]; short vx, vy;
    char p7[0x9c - 0x80]; unsigned char b9c; char p8[0xac - 0x9d]; unsigned char bac;
} O;
extern O *BITTEN_OBJECT;
extern void playerAirAccelerateX(void);
extern void ObjAddVelY7E(O *);
extern void PlayerSetAnimIfChanged(O *, int);
extern void spawnImpactEffect(int, int, int, int);
extern void playSFX(int);

/* The player holds on to a bitten object of type 0x18. */
void playerBiteHoldType18(O *o)
{
    short flag;
    if (o->b6 != 1) return;
    o->s20++;
    playerAirAccelerateX();
    *(int *)o->h += o->vx << 8;
    o->vy += 8;
    if (o->vy > 0x680) o->vy = 0x680;
    if (o->vy < -0x680) o->vy = -0x680;
    ObjAddVelY7E(o);
    flag = 0;
    o->y16 += 8;
    if (o->y16 + BITTEN_OBJECT->s70 >= BITTEN_OBJECT->y16) {
        o->y16 = BITTEN_OBJECT->y16 - BITTEN_OBJECT->s70;
        flag = 1;
    }
    if (o->vx < 0) {
        o->h->s2 -= 8;
        if (o->h->s2 <= BITTEN_OBJECT->h->s2) {
            o->h->s2 = BITTEN_OBJECT->h->s2;
            if (flag) {
                o->s20 = 0;
                playSFX(9);
                PlayerSetAnimIfChanged(o, 0xd);
                spawnImpactEffect(2, o->x12, o->y16, o->z1a);
                o->b6++;
            }
        }
    } else {
        o->y16 += 8;
        if (o->y16 + BITTEN_OBJECT->s70 >= BITTEN_OBJECT->y16) {
            o->y16 = BITTEN_OBJECT->y16 - BITTEN_OBJECT->s70;
            flag++;
        }
        o->h->s2 += 8;
        if (o->h->s2 >= BITTEN_OBJECT->h->s2) {
            o->h->s2 = BITTEN_OBJECT->h->s2;
            if (flag) {
                o->s20 = 0;
                playSFX(9);
                PlayerSetAnimIfChanged(o, 0xd);
                spawnImpactEffect(2, o->x12, o->y16, o->z1a);
                o->b6++;
            }
        }
    }
    if (o->s20 > 10) {
        o->s20 = 0;
        playSFX(9);
        PlayerSetAnimIfChanged(o, 0xd);
        spawnImpactEffect(2, o->x12, o->y16, o->z1a);
        o->b6++;
    }
}
#endif
