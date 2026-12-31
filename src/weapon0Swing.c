// FUNC 800317c0 6188 MAIN0
// MATCHING 800317c0 6188
// VERSION SLPS_01144 slps01144 800327F8 6056
#if defined(VERSION_SLPS_01144)
#include "spad.h"
#include "gv6.h"
#include "gvars.h"
#include "TOBJ.H"
typedef struct { short x, y; } XY;
typedef struct {
    char p0[4];
    unsigned char b04, step, state, substep;
    char p8[0x14 - 8];
    Fix16 y;
    char p18[0x2e - 0x18];
    unsigned short animFrame;
    char p30[0x40 - 0x30];
    Fix16 *h;
    Fix16 *d;
    char p48[0x8c - 0x48];
    int d8c;
    char p90[0x9d - 0x90];
    unsigned char b9d, b9e;
    char p9f[0xa4 - 0x9f];
    unsigned char ba4, ba5;
    char pa6[0xac - 0xa6];
    unsigned char bac;
    char pad[0xe4 - 0xad];
    int de4;
} P38;
typedef struct {
    unsigned char b0;
    char p1[5];
    unsigned char b6, b7, b8;
    char p9[0x22 - 9];
    unsigned short w22;
    char p24[4];
    unsigned short w28, w2a, w2c, w2e;
} G330;
typedef struct {
    char p0[0xc];
    unsigned char b0c, b0d;
    short w0e;
    char p10[0x30 - 0x10];
    short w30, w32, w34, w36;
} G338;
typedef struct { short a, b, c; } D600;
extern P38 PLAYER;
extern Fix16 *PLAYER_H;
extern G330 *PLAYER_EXT;
extern G338 *WEAPON_STATE;
extern D600 WEAPON_BEND_PARAMS;
extern short WEAPON_SWING_TABLE[], D_8007A072[];
static short D_8007A074[22] = {
    0, 0x40, -0x10, 0x7f, 0x40, 0x10, 0, 0x40,
    -0x10, 0x7f, 0x60, 0x10, 0x20, 0x20, -0x10, 0x60,
    0x70, 0x10, 0x40, 0x10, -0x10, 0x40,
};
extern short WEAPON_HEAD_OFFSETS[], D_8007A04E[];
extern unsigned char *GRABBED_OBJECT;
extern unsigned char GAME_EQUIPPED_WEAPON;
extern int BITTEN_OBJECT;
extern short MulCos(int, int);
extern short MulNegSinScaled(int, int);
extern void SfxPlay(int);
extern void SfxPlay2(int, int);
extern void AnimJump(TObj *, int);
extern int AnimAdvance(TObj *);
extern void ObjApplyVelocity(TObj *);
extern void weaponSetPlayerAnimA(TObj *);
extern void weaponSetPlayerAnimB(TObj *);
extern void func_800323A8(TObj *);   /* the JP weaponSetPlayerAnimC (between B 8003229C and A 800324B4, as PAL's 800313C8 sits between 800312E8 and 800314A8) */
#define weaponSetPlayerAnimC func_800323A8
extern short probeCollisionAtDepthB(TObj *, int, int);
extern void spawnImpactEffect(int, int, int, int);
extern void spawnWeaponHitDebris(int, int, int, int);
extern void spawnWeaponPoolType12Object(TObj *, int, int, int);
extern short angleBetweenPoints(XY, XY);
extern void func_800EFBEC(TObj *);
extern void startPadVibration(int, int, int, int);
extern void weaponCalcBentOffset(D600 *, int, short *, short *);
extern void FUN_800efc04(TObj *);

#define IDX(o, i) \
    i = o->step * 6; \
    switch (o->animFrame) { \
    case 0: case 1: case 2: case 3: break; \
    case 4: case 5: i += 2; break; \
    case 6: case 7: i += 4; break; \
    }

#define TB(o) ((short)(o->animFrame + o->animFrame * 2))

#define PADOK() ((*(volatile unsigned short *)&GV6.s70 & SPAD.s3c8) && PLAYER.b04 == 1 && PLAYER.ba4 == 0)

/* State machine of weapon type 0: launches the head, extends and pulls back the chain, moves the player's
 * animation with it and checks walls. */
void func_800327F8(TObj *o)
{
    XY t, c;
    short dx, dy;
    short i;
    short v;
    short n;
    int k;
    short v2;

    PLAYER_EXT->w2e = 0xffff;
    switch (o->state) {
    case 0:
        o->animFrame = PLAYER.animFrame;
        PLAYER.b9d = 1;
        PLAYER_EXT->b7 = o->animFrame;
        v = D_8007A074[TB(o)];
        o->b0a = 0;
        o->active = 2;
        o->waa = v;
        WEAPON_STATE->b0c = 0;
        PLAYER_EXT->w22 = 0;
        WEAPON_BEND_PARAMS.b = 0;
        WEAPON_STATE->w30 = 1;
        WEAPON_STATE->w32 = 0;
        WEAPON_STATE->w34 = 0;
        WEAPON_STATE->w36 = 0;
        o->wa8 = 0;
        if (PLAYER.b9e == 4 || PLAYER.b9e == 7) {
            o->d94 = (int)GRABBED_OBJECT;
            *GRABBED_OBJECT = 2;
        }
        IDX(o, i);
        if (o->animFrame & 1) dx = 160 - WEAPON_HEAD_OFFSETS[i];
        else dx = WEAPON_HEAD_OFFSETS[i] - 32;
        dy = D_8007A04E[i];
        if (o->animFrame >= 6) {
            k = PLAYER_H->p.whole + MulCos((unsigned char)dx, dy);
            if (o->animFrame & 1) v2 = k - 4;
            else v2 = k + 4;
            o->velX = v2;
            o->velY = PLAYER.y.p.whole + MulNegSinScaled((unsigned char)dx, dy);
        } else {
            o->velX = PLAYER_H->p.whole + MulCos((unsigned char)dx, dy);
            o->velY = PLAYER.y.p.whole + MulNegSinScaled((unsigned char)dx, dy);
        }
        o->h->p.whole = o->velX + MulCos(((unsigned short)o->waa + 0x80) & 0xff, 16);
        o->y.p.whole = o->velY + MulNegSinScaled(((unsigned short)o->waa + 0x80) & 0xff, 16);
        o->d->p.whole = PLAYER.d->p.whole;
        o->ba5 = 1;
        o->box0 = 6;
        o->box2 = 6;
        o->box1 = 12;
        o->box3 = 12;
        WEAPON_STATE->b0d = 0;
        switch (PLAYER_EXT->b0) {
        case 2:
            o->wa8 = 0x1400;
            SfxPlay2(3, 2);
            o->w98 = 1;
            break;
        case 1:
            o->wa8 = 0x1900;
            SfxPlay2(3, 8);
            o->w98 = 2;
            break;
        }
        o->velH = MulCos(o->waa, o->wa8);
        o->velV = MulNegSinScaled(o->waa, o->wa8);
        PLAYER_EXT->w28 = 0xffff;
        PLAYER_EXT->w2a = 0xffff;
        weaponSetPlayerAnimA(o);
        AnimJump((TObj *)&PLAYER, 0);
        o->waa += 0x80;
        o->state++;
        break;
    case 1:
        AnimAdvance((TObj *)&PLAYER);
        IDX(o, i);
        if (o->animFrame & 1) dx = 160 - WEAPON_HEAD_OFFSETS[i];
        else dx = WEAPON_HEAD_OFFSETS[i] - 32;
        dy = D_8007A04E[i];
        if (o->animFrame >= 6) {
            k = PLAYER_H->p.whole + MulCos((unsigned char)dx, dy);
            if (o->animFrame & 1) v2 = k - 4;
            else v2 = k + 4;
            o->velX = v2;
            o->velY = PLAYER.y.p.whole + MulNegSinScaled((unsigned char)dx, dy);
        } else {
            o->velX = PLAYER_H->p.whole + MulCos((unsigned char)dx, dy);
            o->velY = PLAYER.y.p.whole + MulNegSinScaled((unsigned char)dx, dy);
        }
        o->h->p.whole = o->velX + MulCos((unsigned char)o->waa, 16);
        o->y.p.whole = o->velY + MulNegSinScaled((unsigned char)o->waa, 16);
        {
            n = TB(o);
            o->waa += D_8007A072[n];
            if (o->animFrame & 1) {
                if (o->waa < D_8007A072[n + 1] + 0x40) {
                    weaponSetPlayerAnimB(o);
                    o->waa = D_8007A072[n + 1];
                    WEAPON_STATE->b0c = 1;
                    PLAYER.d8c = 0;
                    o->timer = 1;
                    o->state++;
                }
            } else {
                if (o->waa > D_8007A072[n + 1] + 0xc0) {
                    weaponSetPlayerAnimB(o);
                    o->waa = D_8007A072[n + 1];
                    WEAPON_STATE->b0c = 1;
                    PLAYER.d8c = 0;
                    o->timer = 1;
                    o->state++;
                }
            }
        }
        break;
    case 2:
        if (o->timer != 0 && --o->timer <= 0) {
            o->timer = 0;
            o->active = 1;
            o->state++;
        }
    case 3:
        WEAPON_STATE->w30 += (short)o->wa8 >> 8;
        if (WEAPON_STATE->w30 > 0x60 - PLAYER_EXT->b0 * 16)
            WEAPON_STATE->w30 = 0x60 - (PLAYER_EXT->b0 << 4);
        WEAPON_STATE->w32 -= ((short)o->wa8 >> 8) * 2;
        if (WEAPON_STATE->w32 < 0) WEAPON_STATE->w32 = 0;
        {
            short s = o->wa8 - 0x200;
            o->wa8 = s;
            o->velH = MulCos(o->waa, s);
        }
        o->velV = MulNegSinScaled(o->waa, o->wa8);
        ObjApplyVelocity(o);
        if (o->active == 1 && probeCollisionAtDepthB(o, o->h->p.whole, o->y.p.whole) != 0) {
            spawnImpactEffect(1, o->a.p.whole, o->y.p.whole, o->b.p.whole);
            SfxPlay(5);
            o->wa8 = 0x4ff;
        }
        PLAYER.d8c = 0;
        if (o->wa8 >= 0x500) break;
        {
            unsigned short w = D_8007A074[TB(o)];
            o->waa = w;
            o->velX = o->h->p.whole + MulCos((w + 0x80) & 0xff, 24);
        }
        o->velY = o->y.p.whole + MulNegSinScaled(((unsigned short)o->waa + 0x80) & 0xff, 24);
        {
            G338 *q = WEAPON_STATE;
            q->b0c = 2;
            q->w32 = 0;
            WEAPON_STATE->w0e = 0;
        }
        if (o->visible) {
            int x = o->a.p.whole;
            spawnWeaponPoolType12Object(o, (short)((o->animFrame & 1) ? x - 16 : x + 16), o->y.p.whole, o->b.p.whole);
        }
        o->state++;
        break;
    case 4:
        WEAPON_STATE->w30 -= ((short)o->wa8 >> 8) * 2;
        if (WEAPON_STATE->w30 < 0) WEAPON_STATE->w30 = 0;
        o->h->p.whole = o->velX + MulCos(((unsigned short)o->waa + (unsigned short)WEAPON_STATE->w0e) & 0xff, 24);
        o->y.p.whole = o->velY + MulNegSinScaled(((unsigned short)o->waa + (unsigned short)WEAPON_STATE->w0e) & 0xff, 24);
        WEAPON_STATE->w0e += D_8007A072[TB(o)] >> 1;
        PLAYER.d8c = 0;
        if (o->animFrame & 1) {
            {
                unsigned char b = 1;
                if (WEAPON_STATE->w0e < -32) b = 2;
                WEAPON_STATE->b0d = b;
            }
            if (WEAPON_STATE->w0e >= -64) break;
            o->waa = ((unsigned short)o->waa + (unsigned short)WEAPON_STATE->w0e) & 0xff;
            WEAPON_STATE->b0c = 3;
            weaponSetPlayerAnimC(o);
            AnimJump((TObj *)&PLAYER, 0);
            WEAPON_STATE->w0e = (D_8007A072[TB(o) + 1] - 0x40) & 0xff;
            o->ba5 = 0;
            o->active = 2;
            o->state++;
        } else {
            {
                unsigned char b = 1;
                if (WEAPON_STATE->w0e > 32) b = 2;
                WEAPON_STATE->b0d = b;
            }
            if (WEAPON_STATE->w0e <= 64) break;
            o->waa = ((unsigned short)o->waa + (unsigned short)WEAPON_STATE->w0e) & 0xff;
            WEAPON_STATE->b0c = 3;
            weaponSetPlayerAnimC(o);
            AnimJump((TObj *)&PLAYER, 0);
            WEAPON_STATE->w0e = (D_8007A072[TB(o) + 1] + 0x40) & 0xff;
            o->ba5 = 0;
            o->active = 2;
            o->state++;
        }
        break;
    case 5:
        WEAPON_STATE->b0d = 0;
        o->wa8 = 0x1400;
        WEAPON_STATE->w30 += 20;
        if (WEAPON_STATE->w30 > 0x60 - PLAYER_EXT->b0 * 16)
            WEAPON_STATE->w30 = 0x60 - (PLAYER_EXT->b0 << 4);
        WEAPON_STATE->w32 -= (short)o->wa8 >> 8;
        if (WEAPON_STATE->w32 < 0) WEAPON_STATE->w32 = 0;
        if (o->animFrame & 1) o->velX = PLAYER_H->p.whole + 16;
        else o->velX = PLAYER_H->p.whole - 16;
        o->velY = PLAYER.y.p.whole - 16;
        t.x = o->velX + MulCos(WEAPON_STATE->w0e, 12);
        t.y = o->velY + MulNegSinScaled(WEAPON_STATE->w0e, 12);
        c.x = o->h->p.whole;
        c.y = o->y.p.whole;
        o->waa = angleBetweenPoints(c, t);
        o->velH = MulCos(o->waa, o->wa8);
        o->velV = MulNegSinScaled(o->waa, o->wa8);
        ObjApplyVelocity(o);
        dx = t.x - c.x + 16;
        dy = t.y - c.y + 16;
        if ((unsigned short)dx >= 32 || (unsigned short)dy >= 32) break;
        o->waa = D_8007A074[TB(o)] + 0x80;
        if (o->animFrame & 1) {
            {
                short pv = PLAYER_H->p.whole;
                o->waa = (*(volatile unsigned short *)&o->waa + 0x40) & 0xff;
                o->velX = pv + 16;
            }
        } else {
            {
                short pv = PLAYER_H->p.whole;
                o->waa = (*(volatile unsigned short *)&o->waa - 0x40) & 0xff;
                o->velX = pv - 16;
            }
        }
        o->velY = PLAYER.y.p.whole - 16;
        o->h->p.whole = o->velX + MulCos(o->waa, 12);
        o->y.p.whole = o->velY + MulNegSinScaled(o->waa, 12);
        WEAPON_STATE->w32 = 0;
        WEAPON_STATE->w0e = 0;
        WEAPON_STATE->b0c = 0;
        PLAYER.b9d = 0;
        o->ba5 = 0;
        o->state++;
        break;
    case 6:
        if (o->animFrame & 1) o->velX = PLAYER_H->p.whole + 16;
        else o->velX = PLAYER_H->p.whole - 16;
        o->velY = PLAYER.y.p.whole - 16;
        AnimAdvance((TObj *)&PLAYER);
        WEAPON_STATE->w0e += D_8007A072[TB(o)];
        if (o->animFrame & 1) {
            if (WEAPON_STATE->w0e < -64) {
                if (PLAYER.b9e == 4 || PLAYER.b9e == 7)
                    *(unsigned char *)o->d94 = PLAYER_EXT->b6;
                if (!PADOK() || PLAYER.bac >= 2 || GVARS.b3f != 0) {
                    func_800EFBEC(&PLAYER);
                    PLAYER.b9d = 0;
                    WEAPON_STATE->b0c = 0;
                    PLAYER_EXT->b0 = 0;
                    o->b04 = 2;
                    o->step = 0;
                    o->state = 0;
                } else {
                    PLAYER.b9d = 0;
                    WEAPON_STATE->w0e = 0;
                    o->waa -= 0x40;
                    o->state++;
                }
            }
        } else if (WEAPON_STATE->w0e > 64) {
            if (PLAYER.b9e == 4 || PLAYER.b9e == 7)
                *(unsigned char *)o->d94 = PLAYER_EXT->b6;
            if (!PADOK() || PLAYER.bac >= 2 || GVARS.b3f != 0) {
                o->b04 = 2;
                o->step = 0;
                o->state = 0;
            } else {
                PLAYER.b9d = 0;
                WEAPON_STATE->w0e = 0;
                o->waa += 0x40;
                o->state++;
            }
        }
        o->h->p.whole = o->velX + MulCos(((unsigned short)o->waa + (unsigned short)WEAPON_STATE->w0e) & 0xff, 12);
        o->y.p.whole = o->velY + MulNegSinScaled(((unsigned short)o->waa + (unsigned short)WEAPON_STATE->w0e) & 0xff, 12);
        break;
    case 7:
        o->animFrame = PLAYER.animFrame;
        weaponSetPlayerAnimA(o);
        AnimJump((TObj *)&PLAYER, 0);
        if ((SPAD.s1f8 & 0xf) == 0) {
            SfxPlay(3);
        }
        AnimJump((TObj *)&PLAYER, PLAYER_EXT->w22 >> 2 & 3);
        n = TB(o);
        WEAPON_BEND_PARAMS.a = 10;
        WEAPON_BEND_PARAMS.b = 2;
        WEAPON_BEND_PARAMS.c = WEAPON_SWING_TABLE[n];
        o->waa += D_8007A072[n];
        if (o->waa >= 0x100) o->waa -= 0x100;
        if (o->waa < 0) o->waa += 0x100;
        IDX(o, i);
        if (o->animFrame & 1) dx = 0x80 - WEAPON_HEAD_OFFSETS[i];
        else dx = WEAPON_HEAD_OFFSETS[i];
        dy = D_8007A04E[i];
        o->velX = PLAYER_H->p.whole + MulCos((unsigned char)dx, dy);
        o->velY = PLAYER.y.p.whole + MulNegSinScaled((unsigned char)dx, dy);
        weaponCalcBentOffset(&WEAPON_BEND_PARAMS, o->waa, &dx, &dy);
        o->h->p.whole = o->velX + dx;
        o->y.p.whole = o->velY + dy;
        if (!PADOK() || GVARS.b3f != 0) {
            PLAYER.b9d = 1;
            PLAYER_EXT->b0 = 2;
            PLAYER_EXT->w22 = 0;
            o->state = 0;
        } else {
            PLAYER_EXT->w22++;
        }
        if (PLAYER_EXT->w22 < 61) break;
        PLAYER_EXT->w22 = 0;
        o->state++;
        break;
    case 8:
        o->animFrame = PLAYER.animFrame;
        weaponSetPlayerAnimA(o);
        AnimJump((TObj *)&PLAYER, 0);
        if ((SPAD.s1f8 & 0xf) == 0) {
            SfxPlay2(3, 6);
        }
        AnimJump((TObj *)&PLAYER, PLAYER_EXT->w22 / 3 & 3);
        o->animFrame = PLAYER.animFrame;
        n = TB(o);
        WEAPON_BEND_PARAMS.a = 16;
        WEAPON_BEND_PARAMS.b = 4;
        WEAPON_BEND_PARAMS.c = WEAPON_SWING_TABLE[n];
        o->waa += D_8007A072[n];
        if (o->waa >= 0x100) o->waa -= 0x100;
        if (o->waa < 0) o->waa += 0x100;
        IDX(o, i);
        if (o->animFrame & 1) dx = 0x80 - WEAPON_HEAD_OFFSETS[i];
        else dx = WEAPON_HEAD_OFFSETS[i];
        dy = D_8007A04E[i];
        o->velX = PLAYER_H->p.whole + MulCos((unsigned char)dx, dy);
        o->velY = PLAYER.y.p.whole + MulNegSinScaled((unsigned char)dx, dy);
        weaponCalcBentOffset(&WEAPON_BEND_PARAMS, o->waa, &dx, &dy);
        o->h->p.whole = o->velX + dx;
        o->y.p.whole = o->velY + dy;
        if (!PADOK() || GVARS.b3f != 0) {
            PLAYER_EXT->b0 = 1;
            PLAYER_EXT->w22 = 0;
            PLAYER.b9d = 1;
            o->state = 0;
        }
        PLAYER_EXT->w22++;
        break;
    }
    if (PLAYER.bac >= 2) {
        char pad[16];
        { extern unsigned char *PLAYER_HELD_OBJECT; BITTEN_OBJECT = PLAYER_HELD_OBJECT; }   /* JP: PLX.p611c, PLAYER + 0xD4 */
        PLAYER_EXT->b8 = 0;
        PLAYER.step = 14;
        PLAYER.ba5 = 0;
        PLAYER.state = 0;
        PLAYER.substep = 0;
        PLAYER_EXT->w2c = 13;
        if (PLAYER_EXT->w2e != 13) {
            FUN_800efc04(o);
            AnimJump(o, 0);
            PLAYER_EXT->w2e = PLAYER_EXT->w2c;
        }
        PLAYER_EXT->w2e = 0xffff;
        PLAYER.b9d = 0;
        WEAPON_STATE->b0c = 0;
        PLAYER_EXT->b0 = 0;
        o->b04 = 2;
        o->step = 0;
        o->state = 0;
    }
}
#else
#include "spad.h"
#include "gv6.h"
#include "gvars.h"
#include "TOBJ.H"
typedef struct { short x, y; } XY;
typedef struct {
    char p0[4];
    unsigned char b04, step, state, substep;
    char p8[0x14 - 8];
    Fix16 y;
    char p18[0x2e - 0x18];
    unsigned short animFrame;
    char p30[0x40 - 0x30];
    Fix16 *h;
    Fix16 *d;
    char p48[0x8c - 0x48];
    int d8c;
    char p90[0x9d - 0x90];
    unsigned char b9d, b9e;
    char p9f[0xa4 - 0x9f];
    unsigned char ba4, ba5;
    char pa6[0xac - 0xa6];
    unsigned char bac;
    char pad[0xe4 - 0xad];
    int de4;
} P38;
typedef struct {
    unsigned char b0;
    char p1[5];
    unsigned char b6, b7, b8;
    char p9[0x22 - 9];
    unsigned short w22;
    char p24[4];
    unsigned short w28, w2a, w2c, w2e;
} G330;
typedef struct {
    char p0[0xc];
    unsigned char b0c, b0d;
    short w0e;
    char p10[0x30 - 0x10];
    short w30, w32, w34, w36;
} G338;
typedef struct { short a, b, c; } D600;
extern P38 PLAYER;
extern Fix16 *PLAYER_H;
extern G330 *PLAYER_EXT;
extern G338 *WEAPON_STATE;
extern D600 WEAPON_BEND_PARAMS;
extern short WEAPON_SWING_TABLE[], D_8007A072[];
static short D_8007A074[22] = {
    0, 0x40, -0x10, 0x7f, 0x40, 0x10, 0, 0x40,
    -0x10, 0x7f, 0x60, 0x10, 0x20, 0x20, -0x10, 0x60,
    0x70, 0x10, 0x40, 0x10, -0x10, 0x40,
};
extern short WEAPON_HEAD_OFFSETS[], D_8007A04E[];
extern unsigned char *GRABBED_OBJECT;
extern unsigned char GAME_EQUIPPED_WEAPON;
extern int BITTEN_OBJECT;
extern short MulCos(int, int);
extern short MulNegSinScaled(int, int);
extern void SfxPlay(int);
extern void SfxPlay2(int, int);
extern void AnimJump(TObj *, int);
extern int AnimAdvance(TObj *);
extern void ObjApplyVelocity(TObj *);
extern void weaponSetPlayerAnimA(TObj *);
extern void weaponSetPlayerAnimB(TObj *);
extern void weaponSetPlayerAnimC(TObj *);
extern short probeCollisionAtDepthB(TObj *, int, int);
extern void spawnImpactEffect(int, int, int, int);
extern void spawnWeaponHitDebris(int, int, int, int);
extern void spawnWeaponPoolType12Object(TObj *, int, int, int);
extern short angleBetweenPoints(XY, XY);
extern void spawnWeaponTrailObjects(int, TObj *);
extern void startPadVibration(int, int, int, int);
extern void weaponCalcBentOffset(D600 *, int, short *, short *);
extern void FUN_800efc04(TObj *);

#define IDX(o, i) \
    i = o->step * 6; \
    switch (o->animFrame) { \
    case 0: case 1: case 2: case 3: break; \
    case 4: case 5: i += 2; break; \
    case 6: case 7: i += 4; break; \
    }

#define TB(o) ((short)(o->animFrame + o->animFrame * 2))

#define PADOK() ((*(volatile unsigned short *)&GV6.s70 & SPAD.s3c8) && PLAYER.b04 == 1 && PLAYER.ba4 == 0)

/* State machine of weapon type 0: launches the head, extends and pulls back the chain, moves the player's
 * animation with it and checks walls. */
void weapon0Swing(TObj *o)
{
    XY t, c;
    short dx, dy;
    short i;
    short v;
    short n;
    int k;
    short v2;

    PLAYER_EXT->w2e = 0xffff;
    switch (o->state) {
    case 0:
        o->animFrame = PLAYER.animFrame;
        PLAYER.b9d = 1;
        PLAYER_EXT->b7 = o->animFrame;
        v = D_8007A074[TB(o)];
        o->b0a = 0;
        o->active = 2;
        o->waa = v;
        WEAPON_STATE->b0c = 0;
        PLAYER_EXT->w22 = 0;
        WEAPON_BEND_PARAMS.b = 0;
        WEAPON_STATE->w30 = 1;
        WEAPON_STATE->w32 = 0;
        WEAPON_STATE->w34 = 0;
        WEAPON_STATE->w36 = 0;
        o->wa8 = 0;
        if (PLAYER.b9e == 4 || PLAYER.b9e == 7) {
            o->d94 = (int)GRABBED_OBJECT;
            *GRABBED_OBJECT = 2;
        }
        IDX(o, i);
        if (o->animFrame & 1) dx = 160 - WEAPON_HEAD_OFFSETS[i];
        else dx = WEAPON_HEAD_OFFSETS[i] - 32;
        dy = D_8007A04E[i];
        if (o->animFrame >= 6) {
            k = PLAYER_H->p.whole + MulCos((unsigned char)dx, dy);
            if (o->animFrame & 1) v2 = k - 4;
            else v2 = k + 4;
            o->velX = v2;
            o->velY = PLAYER.y.p.whole + MulNegSinScaled((unsigned char)dx, dy);
        } else {
            o->velX = PLAYER_H->p.whole + MulCos((unsigned char)dx, dy);
            o->velY = PLAYER.y.p.whole + MulNegSinScaled((unsigned char)dx, dy);
        }
        o->h->p.whole = o->velX + MulCos(((unsigned short)o->waa + 0x80) & 0xff, 16);
        o->y.p.whole = o->velY + MulNegSinScaled(((unsigned short)o->waa + 0x80) & 0xff, 16);
        o->d->p.whole = PLAYER.d->p.whole;
        o->ba5 = 1;
        o->box0 = 6;
        o->box2 = 6;
        o->box1 = 12;
        o->box3 = 12;
        WEAPON_STATE->b0d = 0;
        switch (PLAYER_EXT->b0) {
        case 2:
            o->wa8 = 0x1400;
            SfxPlay2(3, 2);
            o->w98 = 1;
            break;
        case 1:
            o->wa8 = 0x1900;
            SfxPlay2(3, 8);
            o->w98 = 2;
            break;
        }
        o->velH = MulCos(o->waa, o->wa8);
        o->velV = MulNegSinScaled(o->waa, o->wa8);
        PLAYER_EXT->w28 = 0xffff;
        PLAYER_EXT->w2a = 0xffff;
        weaponSetPlayerAnimA(o);
        AnimJump((TObj *)&PLAYER, 0);
        o->waa += 0x80;
        o->state++;
        break;
    case 1:
        AnimAdvance((TObj *)&PLAYER);
        IDX(o, i);
        if (o->animFrame & 1) dx = 160 - WEAPON_HEAD_OFFSETS[i];
        else dx = WEAPON_HEAD_OFFSETS[i] - 32;
        dy = D_8007A04E[i];
        if (o->animFrame >= 6) {
            k = PLAYER_H->p.whole + MulCos((unsigned char)dx, dy);
            if (o->animFrame & 1) v2 = k - 4;
            else v2 = k + 4;
            o->velX = v2;
            o->velY = PLAYER.y.p.whole + MulNegSinScaled((unsigned char)dx, dy);
        } else {
            o->velX = PLAYER_H->p.whole + MulCos((unsigned char)dx, dy);
            o->velY = PLAYER.y.p.whole + MulNegSinScaled((unsigned char)dx, dy);
        }
        o->h->p.whole = o->velX + MulCos((unsigned char)o->waa, 16);
        o->y.p.whole = o->velY + MulNegSinScaled((unsigned char)o->waa, 16);
        {
            n = TB(o);
            o->waa += D_8007A072[n];
            if (o->animFrame & 1) {
                if (o->waa < D_8007A072[n + 1] + 0x40) {
                    weaponSetPlayerAnimB(o);
                    o->waa = D_8007A072[n + 1];
                    WEAPON_STATE->b0c = 1;
                    PLAYER.d8c = 0;
                    o->timer = 1;
                    o->state++;
                }
            } else {
                if (o->waa > D_8007A072[n + 1] + 0xc0) {
                    weaponSetPlayerAnimB(o);
                    o->waa = D_8007A072[n + 1];
                    WEAPON_STATE->b0c = 1;
                    PLAYER.d8c = 0;
                    o->timer = 1;
                    o->state++;
                }
            }
        }
        break;
    case 2:
        if (o->timer != 0 && --o->timer <= 0) {
            o->timer = 0;
            o->active = 1;
            o->state++;
        }
    case 3:
        WEAPON_STATE->w30 += (short)o->wa8 >> 8;
        if (WEAPON_STATE->w30 > 0x60 - PLAYER_EXT->b0 * 16)
            WEAPON_STATE->w30 = 0x60 - (PLAYER_EXT->b0 << 4);
        WEAPON_STATE->w32 -= ((short)o->wa8 >> 8) * 2;
        if (WEAPON_STATE->w32 < 0) WEAPON_STATE->w32 = 0;
        {
            short s = o->wa8 - 0x200;
            o->wa8 = s;
            o->velH = MulCos(o->waa, s);
        }
        o->velV = MulNegSinScaled(o->waa, o->wa8);
        ObjApplyVelocity(o);
        if (o->active == 1 && probeCollisionAtDepthB(o, o->h->p.whole, o->y.p.whole) != 0) {
            unsigned short u;
            int m;
            spawnImpactEffect(1, o->a.p.whole, o->y.p.whole, o->b.p.whole);
            u = SPAD.s282;
            m = u >> 5 & 0xf;
            if ((u & 0x3000) == 0 && m < 4 && m != 0)
                spawnWeaponHitDebris(o->h->p.whole, o->y.p.whole, o->d->p.whole, (unsigned char)o->animFrame);
            SfxPlay(5);
            o->wa8 = 0x4ff;
        }
        PLAYER.d8c = 0;
        if (o->wa8 >= 0x500) break;
        {
            unsigned short w = D_8007A074[TB(o)];
            o->waa = w;
            o->velX = o->h->p.whole + MulCos((w + 0x80) & 0xff, 24);
        }
        o->velY = o->y.p.whole + MulNegSinScaled(((unsigned short)o->waa + 0x80) & 0xff, 24);
        {
            G338 *q = WEAPON_STATE;
            q->b0c = 2;
            q->w32 = 0;
            WEAPON_STATE->w0e = 0;
        }
        if (o->visible) {
            int x = o->a.p.whole;
            spawnWeaponPoolType12Object(o, (short)((o->animFrame & 1) ? x - 16 : x + 16), o->y.p.whole, o->b.p.whole);
        }
        o->state++;
        break;
    case 4:
        WEAPON_STATE->w30 -= ((short)o->wa8 >> 8) * 2;
        if (WEAPON_STATE->w30 < 0) WEAPON_STATE->w30 = 0;
        o->h->p.whole = o->velX + MulCos(((unsigned short)o->waa + (unsigned short)WEAPON_STATE->w0e) & 0xff, 24);
        o->y.p.whole = o->velY + MulNegSinScaled(((unsigned short)o->waa + (unsigned short)WEAPON_STATE->w0e) & 0xff, 24);
        WEAPON_STATE->w0e += D_8007A072[TB(o)] >> 1;
        PLAYER.d8c = 0;
        if (o->animFrame & 1) {
            {
                unsigned char b = 1;
                if (WEAPON_STATE->w0e < -32) b = 2;
                WEAPON_STATE->b0d = b;
            }
            if (WEAPON_STATE->w0e >= -64) break;
            o->waa = ((unsigned short)o->waa + (unsigned short)WEAPON_STATE->w0e) & 0xff;
            WEAPON_STATE->b0c = 3;
            weaponSetPlayerAnimC(o);
            AnimJump((TObj *)&PLAYER, 0);
            WEAPON_STATE->w0e = (D_8007A072[TB(o) + 1] - 0x40) & 0xff;
            o->ba5 = 0;
            o->active = 2;
            o->state++;
        } else {
            {
                unsigned char b = 1;
                if (WEAPON_STATE->w0e > 32) b = 2;
                WEAPON_STATE->b0d = b;
            }
            if (WEAPON_STATE->w0e <= 64) break;
            o->waa = ((unsigned short)o->waa + (unsigned short)WEAPON_STATE->w0e) & 0xff;
            WEAPON_STATE->b0c = 3;
            weaponSetPlayerAnimC(o);
            AnimJump((TObj *)&PLAYER, 0);
            WEAPON_STATE->w0e = (D_8007A072[TB(o) + 1] + 0x40) & 0xff;
            o->ba5 = 0;
            o->active = 2;
            o->state++;
        }
        break;
    case 5:
        WEAPON_STATE->b0d = 0;
        o->wa8 = 0x1400;
        WEAPON_STATE->w30 += 20;
        if (WEAPON_STATE->w30 > 0x60 - PLAYER_EXT->b0 * 16)
            WEAPON_STATE->w30 = 0x60 - (PLAYER_EXT->b0 << 4);
        WEAPON_STATE->w32 -= (short)o->wa8 >> 8;
        if (WEAPON_STATE->w32 < 0) WEAPON_STATE->w32 = 0;
        if (o->animFrame & 1) o->velX = PLAYER_H->p.whole + 16;
        else o->velX = PLAYER_H->p.whole - 16;
        o->velY = PLAYER.y.p.whole - 16;
        t.x = o->velX + MulCos(WEAPON_STATE->w0e, 12);
        t.y = o->velY + MulNegSinScaled(WEAPON_STATE->w0e, 12);
        c.x = o->h->p.whole;
        c.y = o->y.p.whole;
        o->waa = angleBetweenPoints(c, t);
        o->velH = MulCos(o->waa, o->wa8);
        o->velV = MulNegSinScaled(o->waa, o->wa8);
        ObjApplyVelocity(o);
        dx = t.x - c.x + 16;
        dy = t.y - c.y + 16;
        if ((unsigned short)dx >= 32 || (unsigned short)dy >= 32) break;
        o->waa = D_8007A074[TB(o)] + 0x80;
        if (o->animFrame & 1) {
            {
                short pv = PLAYER_H->p.whole;
                o->waa = (*(volatile unsigned short *)&o->waa + 0x40) & 0xff;
                o->velX = pv + 16;
            }
        } else {
            {
                short pv = PLAYER_H->p.whole;
                o->waa = (*(volatile unsigned short *)&o->waa - 0x40) & 0xff;
                o->velX = pv - 16;
            }
        }
        o->velY = PLAYER.y.p.whole - 16;
        o->h->p.whole = o->velX + MulCos(o->waa, 12);
        o->y.p.whole = o->velY + MulNegSinScaled(o->waa, 12);
        WEAPON_STATE->w32 = 0;
        WEAPON_STATE->w0e = 0;
        WEAPON_STATE->b0c = 0;
        PLAYER.b9d = 0;
        o->ba5 = 0;
        o->state++;
        break;
    case 6:
        if (o->animFrame & 1) o->velX = PLAYER_H->p.whole + 16;
        else o->velX = PLAYER_H->p.whole - 16;
        o->velY = PLAYER.y.p.whole - 16;
        AnimAdvance((TObj *)&PLAYER);
        WEAPON_STATE->w0e += D_8007A072[TB(o)];
        if (o->animFrame & 1) {
            if (WEAPON_STATE->w0e < -64) {
                if (PLAYER.b9e == 4 || PLAYER.b9e == 7)
                    *(unsigned char *)o->d94 = PLAYER_EXT->b6;
                if (PADOK() && PLAYER.bac < 2 && GVARS.b3f == 0) {
                    spawnWeaponTrailObjects(GAME_EQUIPPED_WEAPON, o);
                    PLAYER.b9d = 0;
                    WEAPON_STATE->w0e = 0;
                    o->waa -= 0x40;
                    o->state++;
                } else {
                    PLAYER.b9d = 0;
                    WEAPON_STATE->b0c = 0;
                    PLAYER_EXT->b0 = 0;
                    o->b04 = 2;
                    o->step = 0;
                    o->state = 0;
                }
            }
        } else if (WEAPON_STATE->w0e > 64) {
            if (PLAYER.b9e == 4 || PLAYER.b9e == 7)
                *(unsigned char *)o->d94 = PLAYER_EXT->b6;
            if (!PADOK() || PLAYER.bac >= 2 || GVARS.b3f != 0) {
                PLAYER.b9d = 0;
                WEAPON_STATE->b0c = 0;
                PLAYER_EXT->b0 = 0;
                o->b04 = 2;
                o->step = 0;
                o->state = 0;
            } else {
                spawnWeaponTrailObjects(GAME_EQUIPPED_WEAPON, o);
                PLAYER.b9d = 0;
                WEAPON_STATE->w0e = 0;
                o->waa += 0x40;
                o->state++;
            }
        }
        o->h->p.whole = o->velX + MulCos(((unsigned short)o->waa + (unsigned short)WEAPON_STATE->w0e) & 0xff, 12);
        o->y.p.whole = o->velY + MulNegSinScaled(((unsigned short)o->waa + (unsigned short)WEAPON_STATE->w0e) & 0xff, 12);
        break;
    case 7:
        o->animFrame = PLAYER.animFrame;
        weaponSetPlayerAnimA(o);
        AnimJump((TObj *)&PLAYER, 0);
        if ((SPAD.s1f8 & 0xf) == 0) {
            startPadVibration(0, 0, 0xc0, 2);
            SfxPlay(3);
        }
        AnimJump((TObj *)&PLAYER, PLAYER_EXT->w22 >> 2 & 3);
        n = TB(o);
        WEAPON_BEND_PARAMS.a = 10;
        WEAPON_BEND_PARAMS.b = 2;
        WEAPON_BEND_PARAMS.c = WEAPON_SWING_TABLE[n];
        o->waa += D_8007A072[n];
        if (o->waa >= 0x100) o->waa -= 0x100;
        if (o->waa < 0) o->waa += 0x100;
        IDX(o, i);
        if (o->animFrame & 1) dx = 0x80 - WEAPON_HEAD_OFFSETS[i];
        else dx = WEAPON_HEAD_OFFSETS[i];
        dy = D_8007A04E[i];
        o->velX = PLAYER_H->p.whole + MulCos((unsigned char)dx, dy);
        o->velY = PLAYER.y.p.whole + MulNegSinScaled((unsigned char)dx, dy);
        weaponCalcBentOffset(&WEAPON_BEND_PARAMS, o->waa, &dx, &dy);
        o->h->p.whole = o->velX + dx;
        o->y.p.whole = o->velY + dy;
        if (!PADOK() || GVARS.b3f != 0) {
            PLAYER.b9d = 1;
            PLAYER_EXT->b0 = 2;
            PLAYER_EXT->w22 = 0;
            o->state = 0;
        } else {
            PLAYER_EXT->w22++;
        }
        if (PLAYER_EXT->w22 < 61) break;
        PLAYER_EXT->w22 = 0;
        o->state++;
        break;
    case 8:
        o->animFrame = PLAYER.animFrame;
        weaponSetPlayerAnimA(o);
        AnimJump((TObj *)&PLAYER, 0);
        if ((SPAD.s1f8 & 0xf) == 0) {
            startPadVibration(0, 0, 0xff, 2);
            SfxPlay2(3, 6);
        }
        AnimJump((TObj *)&PLAYER, PLAYER_EXT->w22 / 3 & 3);
        o->animFrame = PLAYER.animFrame;
        n = TB(o);
        WEAPON_BEND_PARAMS.a = 16;
        WEAPON_BEND_PARAMS.b = 4;
        WEAPON_BEND_PARAMS.c = WEAPON_SWING_TABLE[n];
        o->waa += D_8007A072[n];
        if (o->waa >= 0x100) o->waa -= 0x100;
        if (o->waa < 0) o->waa += 0x100;
        IDX(o, i);
        if (o->animFrame & 1) dx = 0x80 - WEAPON_HEAD_OFFSETS[i];
        else dx = WEAPON_HEAD_OFFSETS[i];
        dy = D_8007A04E[i];
        o->velX = PLAYER_H->p.whole + MulCos((unsigned char)dx, dy);
        o->velY = PLAYER.y.p.whole + MulNegSinScaled((unsigned char)dx, dy);
        weaponCalcBentOffset(&WEAPON_BEND_PARAMS, o->waa, &dx, &dy);
        o->h->p.whole = o->velX + dx;
        o->y.p.whole = o->velY + dy;
        if (!PADOK() || GVARS.b3f != 0) {
            PLAYER_EXT->b0 = 1;
            PLAYER_EXT->w22 = 0;
            PLAYER.b9d = 1;
            o->state = 0;
        }
        PLAYER_EXT->w22++;
        break;
    }
    if (PLAYER.bac >= 2) {
        char pad[16];
        BITTEN_OBJECT = PLAYER.de4;
        PLAYER_EXT->b8 = 0;
        PLAYER.step = 14;
        PLAYER.ba5 = 0;
        PLAYER.state = 0;
        PLAYER.substep = 0;
        PLAYER_EXT->w2c = 13;
        if (PLAYER_EXT->w2e != 13) {
            FUN_800efc04(o);
            AnimJump(o, 0);
            PLAYER_EXT->w2e = PLAYER_EXT->w2c;
        }
        PLAYER_EXT->w2e = 0xffff;
        PLAYER.b9d = 0;
        WEAPON_STATE->b0c = 0;
        PLAYER_EXT->b0 = 0;
        o->b04 = 2;
        o->step = 0;
        o->state = 0;
    }
}
#endif
