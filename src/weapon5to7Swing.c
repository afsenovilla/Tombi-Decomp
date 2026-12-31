// FUNC 80033b44 5056 MAIN0
// MATCHING 80033b44 5056
// VERSION SLPS_01144 slps01144 80034AA8 4996
// VERSION BETA_980203 beta980203 800362D0 5020
#if defined(VERSION_SLPS_01144)
/* Case 1 tail: x/y as block-local ints declared inside each branch (separate pseudos, compare cross-jumped). Debt: frame pad block at the end. */
/* Pad: the 8-B frame chunks are combine USEs of dead pseudos (sll-16/li -65536 folded away, cc1 -dc); type brute force, compound/short-temp forms, inline vs macro, cast/& forms did not add 16 B without changing code. */
#include "TOBJ.H"
typedef struct V2 { short x, y; } V2;
typedef struct {
    unsigned char b0; char p1[6]; unsigned char b7; char p8[0x22 - 8];
    unsigned short w22; char p24[4]; unsigned short w28, w2a; char p2c[2]; unsigned short w2e;
} P;
typedef struct { short w0, w2, w4; } D600;
extern P *PLAYER_EXT;
extern TObj PLAYER;
extern unsigned char DAT_800a60d5[];
extern unsigned char DAT_800a60d6[];
extern unsigned char *GRABBED_OBJECT;
extern D600 WEAPON_BEND_PARAMS;
extern unsigned short WEAPON_HEAD_OFFSETS[];
extern unsigned short WEAPON_SWING_TABLE[];
extern short DAT_8007a072[];
extern unsigned char GAME_EQUIPPED_WEAPON[];
extern volatile unsigned short PAD_PRESSED[];
extern unsigned short BUTTON_MASK_C;
extern unsigned short TICK_COUNT;
extern unsigned char PLAYER_STATE, DAT_800a60dc, DAT_800a60e4, DAT_800a60fe, DAT_800a60ff;
extern unsigned char DAT_8009c93f, DAT_8009c990;
extern short MulCos(int, int);
extern short MulNegSinScaled(int, int);
extern void SfxPlay(int);
extern void SfxPlay2(int, int);
extern void weaponSetPlayerAnimA(TObj *);
extern void AnimJump(TObj *, int);
extern int AnimAdvance(TObj *);
extern void func_800EF1C8(int, int, int, int);
#define EFX0() func_800EF1C8(0, o->a.p.whole, o->y.p.whole, o->b.p.whole)
extern void weapon5to7StartSpin(TObj *);
extern short weaponFindNearestTarget(TObj *);
extern short weapon5to7HitWall(TObj *);
extern void ObjApplyVelocity(TObj *);
extern short angleBetweenPoints(V2, V2);
extern void weapon5to7UpdatePlayerStep(TObj *);
extern void startPadVibration(int, int, int, int);
extern void weaponCalcBentOffset(D600 *, int, short *, short *);

/* Gets the angle towards the player. */
static __inline__ short dir(TObj *o)
{
    V2 b, a;
    a.x = o->h->p.whole;
    a.y = o->y.p.whole;
    b.x = PLAYER.h->p.whole;
    b.y = PLAYER.y.p.whole;
    return angleBetweenPoints(a, b);
}
#define DIR dir

/* Checks if the player is near enough to the object. */
static __inline__ short near(TObj *o, int d, int w)
{
    if ((unsigned short)(PLAYER.h->p.whole - o->h->p.whole + d) > w) return 0;
    if ((unsigned short)(PLAYER.y.p.whole - o->y.p.whole + d) > w) return 0;
    return 1;
}

#define SPIN(o) \
    { if ((o)->animFrame & 1) (o)->d88 = ((o)->d88 + 0x300) & 0xfff; else (o)->d88 = ((o)->d88 - 0x300) & 0xfff; }

#define IDX(o, idx) \
    idx = (o)->step * 6; \
    switch ((o)->animFrame) { \
    case 0: case 1: case 2: case 3: break; \
    case 4: case 5: idx += 2; break; \
    case 6: case 7: idx += 4; break; \
    }

/* State machine of weapon types 5 to 7: throw, flight towards the nearest target and return. */
void func_80034AA8(TObj *o)
{
    V2 vb, va;
    short a, r;
    short idx;
    short k;
    short s;
    int f;
    unsigned short w;
    unsigned char c;
    unsigned short cc;
    unsigned char *q;
    P *p;

    switch (o->state) {
    case 0:
        p = PLAYER_EXT;
        o->animFrame = PLAYER.animFrame;
        DAT_800a60d5[0] = 1;
        p->b7 = o->animFrame;
        k = DAT_8007a072[(short)(o->animFrame + o->animFrame * 2) + 1];
        o->active = 2;
        o->waa = k;
        *(unsigned short *)((char *)PLAYER_EXT + 0x22) = 0;
        WEAPON_BEND_PARAMS.w2 = 0;
        o->wa8 = 0;
        o->w74 = 0;
        o->b6b = 0;
        c = DAT_800a60d6[0];
        o->b6b = c;
        switch (c) {
        case 4:
            q = GRABBED_OBJECT;
            k = *q;
            o->w74 = k;
            *q = 2;
            goto set94;
        case 7:
            p = (P *)GRABBED_OBJECT;
            o->w74 = p->b0;
            p->b0 = 5;
        set94:
            o->d94 = (int)GRABBED_OBJECT;
            break;
        }
        IDX(o, idx);
        if (o->animFrame & 1) a = 0xa0 - WEAPON_HEAD_OFFSETS[idx]; else a = WEAPON_HEAD_OFFSETS[idx] - 0x20;
        r = WEAPON_HEAD_OFFSETS[idx + 1];
        o->velX = PLAYER.h->p.whole + MulCos((unsigned char)a, r);
        o->velY = PLAYER.y.p.whole + MulNegSinScaled((unsigned char)a, r);
        o->h->p.whole = o->velX + MulCos(((unsigned short)o->waa + 0x80) & 0xff, 0x10);
        o->y.p.whole = o->velY + MulNegSinScaled(((unsigned short)o->waa + 0x80) & 0xff, 0x10);
        o->d->p.whole = PLAYER.d->p.whole;
        o->ba5 = 1;
        p = PLAYER_EXT;
        o->box0 = 6;
        o->box2 = 6;
        o->box1 = 0xc;
        o->box3 = 0xc;
        f = p->b0;
        switch (f) {
        case 2:
            o->wa8 = 0x1600;
            SfxPlay2(3, 2);
            o->w98 = 1;
            if (GAME_EQUIPPED_WEAPON[0] - 5 == f) o->w98 = 2;
            break;
        case 1:
            o->wa8 = 0x1a00;
            SfxPlay2(3, 8);
            o->w98 = 2;
            break;
        }
        o->velH = MulCos((unsigned char)o->waa, o->wa8);
        o->velV = MulNegSinScaled((unsigned char)o->waa, o->wa8);
        PLAYER_EXT->w28 = 0xffff;
        PLAYER_EXT->w2a = 0xffff;
        weaponSetPlayerAnimA(o);
        AnimJump(&PLAYER, 0);
        o->state++;
        o->waa += 0x80;
        PLAYER_EXT->w2e = 0xffff;
        EFX0(); break;
    case 1:
        SPIN(o);
        o->d84 = 0x100;
        o->d8c = 0;
        AnimAdvance(&PLAYER);
        IDX(o, idx);
        if (o->animFrame & 1) a = 0xa0 - WEAPON_HEAD_OFFSETS[idx]; else a = WEAPON_HEAD_OFFSETS[idx] - 0x20;
        r = WEAPON_HEAD_OFFSETS[idx + 1];
        o->velX = PLAYER.h->p.whole + MulCos((unsigned char)a, r);
        o->velY = PLAYER.y.p.whole + MulNegSinScaled((unsigned char)a, r);
        o->h->p.whole = o->velX + MulCos((unsigned char)o->waa, 0x10);
        o->y.p.whole = o->velY + MulNegSinScaled((unsigned char)o->waa, 0x10);
        k = o->animFrame + o->animFrame * 2;
        o->waa += DAT_8007a072[k];
        if (o->animFrame & 1) {
            int x = (short)o->waa, y = DAT_8007a072[k + 1] + 0x40;
            if (x < y) weapon5to7StartSpin(o);
        } else {
            int y = (short)o->waa, x = DAT_8007a072[k + 1] + 0xc0;
            if (x < y) weapon5to7StartSpin(o);
        }
        EFX0(); break;
    case 2:
        if (o->w7a > 0 && --o->w7a <= 0) o->active = 1;
        SPIN(o);
        o->d84 = (o->d84 - 0x80) & 0xfff;
        {
            int w, cc, g;
            if (o->animFrame & 1) {
                cc = (unsigned short)o->wac;
                w = ((unsigned short)o->waa - 2) & 0xff;
                o->waa = w;
                w = w < cc;
            } else {
                cc = (unsigned short)o->wac;
                w = ((unsigned short)o->waa + 2) & 0xff;
                o->waa = w;
                w = cc < w;
            }
            if (w) o->waa = cc & 0xff;
        }
        if (--o->timer <= 0) {
            short g;
            o->timer = 5;
            g = 0;
            switch (weaponFindNearestTarget(o)) {
            case 0:
            case 1:
                o->timer = 5;
                break;
            case 2:
                o->timer = 5;
                g = 1;
                break;
            }
            o->state = g ? 3 : 2;
        }
        if (weapon5to7HitWall(o) != 0) {
            if (o->animFrame & 1)
                o->waa = (o->waa - 0x40) & 0xff;
            else
                o->waa = (o->waa + 0x40) & 0xff;
            o->state = 4;
            o->timer = 0;
            PLAYER_EXT->w2e = 0xff;
        }
        EFX0();
        break;
    case 3:
        if (o->w7a > 0 && --o->w7a <= 0) o->active = 1;
        SPIN(o);
        o->d84 = (o->d84 - 0x80) & 0xfff;
        {
            int w, cc, g;
            if (o->animFrame & 1) {
                cc = (unsigned short)o->wac;
                w = ((unsigned short)o->waa + 2) & 0xff;
                o->waa = w;
                w = cc < w;
            } else {
                cc = (unsigned short)o->wac;
                w = ((unsigned short)o->waa - 2) & 0xff;
                o->waa = w;
                w = w < cc;
            }
            if (w) o->waa = cc & 0xff;
        }
        if (--o->timer <= 0) {
            short g;
            o->timer = 5;
            g = 0;
            switch (weaponFindNearestTarget(o)) {
            case 0:
            case 1:
                o->timer = 5;
                break;
            case 2:
                o->timer = 5;
                g = 1;
                break;
            }
            o->state = g ? 3 : 2;
        }
        if (weapon5to7HitWall(o) != 0) {
            if (o->animFrame & 1)
                o->waa = (o->waa + 0x40) & 0xff;
            else
                o->waa = (o->waa - 0x40) & 0xff;
            o->state = 4;
            o->timer = 0;
            PLAYER_EXT->w2e = 0xff;
        }
        EFX0();
        break;
    case 4:
        SPIN(o);
        o->d84 = (o->d84 - 0x80) & 0xfff;
        if (--o->timer <= 0) {
            s = DIR(o);
            o->timer = 2;
            o->wac = (s - o->waa) & 0xff;
        }
        if ((unsigned short)o->wac < 0x80)
            o->waa = (o->waa + 10) & 0xff;
        else
            o->waa = (o->waa - 10) & 0xff;
        o->wa8 += 0x80;
        if (o->wa8 > 0x1a00) o->wa8 = 0x1a00;
        o->velH = MulCos(o->waa, o->wa8);
        o->velV = MulNegSinScaled(o->waa, o->wa8);
        ObjApplyVelocity(o);
        if (near(o, 0x20, 0x40)) {
            o->wa8 = 0x1a00;
            o->state = 6;
        }
        func_800EF1C8(1, o->a.p.whole, o->y.p.whole, o->b.p.whole);
        break;
    case 6:
        o->waa = DIR(o);
        SPIN(o);
        o->d84 = (o->d84 - 0x80) & 0xfff;
        o->velH = MulCos((unsigned char)o->waa, o->wa8);
        o->velV = MulNegSinScaled((unsigned char)o->waa, o->wa8);
        ObjApplyVelocity(o);
        if (near(o, 0x10, 0x20)) {
            unsigned int m;
            o->ba5 = 0;
            DAT_800a60d5[0] = 0;
            o->waa = (o->waa - 0x40) & 0xff;
            o->state++;
            m = GAME_EQUIPPED_WEAPON[0] - 5;
            if (o->b6b == 7) {
                *(unsigned char *)o->d94 = o->w74;
                o->b6b = 0;
            }
            if (o->b6b == 4 && ((unsigned char *)o->d94)[2] == 0x1d) {
                *(unsigned char *)o->d94 = o->w74;
                o->b6b = 0;
            }
            if ((PAD_PRESSED[0] & BUTTON_MASK_C) == 0 || PLAYER_STATE != 1 || DAT_800a60dc != 0 ||
                DAT_800a60e4 >= 2 || DAT_800a60fe != 0 || DAT_8009c93f != 0 || m >= 4) {
                o->b04 = 2;
                o->step = 0;
                o->state = 0;
            } else {
                weapon5to7UpdatePlayerStep(o);
            }
        }
        EFX0();
        break;
    case 7:
        SPIN(o);
        o->d8c = 0;
        o->d84 = 0x200;
        o->animFrame = PLAYER.animFrame;
        weaponSetPlayerAnimA(o);
        AnimJump(&PLAYER, 0);
        if ((TICK_COUNT & 0xf) == 0) {
            SfxPlay(3);
        }
        AnimJump(&PLAYER, (PLAYER_EXT->w22 >> 2) & 3);
        k = o->animFrame + o->animFrame * 2;
        WEAPON_BEND_PARAMS.w0 = 10;
        WEAPON_BEND_PARAMS.w2 = 2;
        WEAPON_BEND_PARAMS.w4 = WEAPON_SWING_TABLE[k];
        o->waa += DAT_8007a072[k];
        if (o->waa > 0xff) o->waa -= 0x100;
        if (o->waa < 0) o->waa += 0x100;
        IDX(o, idx);
        if (o->animFrame & 1) a = 0x80 - WEAPON_HEAD_OFFSETS[idx]; else a = WEAPON_HEAD_OFFSETS[idx];
        r = WEAPON_HEAD_OFFSETS[idx + 1];
        o->velX = PLAYER.h->p.whole + MulCos((unsigned char)a, r);
        o->velY = PLAYER.y.p.whole + MulNegSinScaled((unsigned char)a, r);
        weaponCalcBentOffset(&WEAPON_BEND_PARAMS, o->waa, &a, &r);
        o->h->p.whole = o->velX + a;
        o->y.p.whole = o->velY + r;
        if ((PAD_PRESSED[0] & BUTTON_MASK_C) == 0 || PLAYER_STATE != 1 || DAT_800a60dc != 0 || DAT_8009c93f != 0) {
            DAT_800a60fe = 0;
            PLAYER_EXT->b0 = 2;
            PLAYER_EXT->w22 = 0;
            o->state = 0;
        } else {
            PLAYER_EXT->w22++;
        }
        if (PLAYER_EXT->w22 > 0x3c) {
            PLAYER_EXT->w22 = 0;
            o->state++;
        }
        break;
    case 8:
        SPIN(o);
        o->d8c = 0;
        o->d84 = 0x200;
        o->animFrame = PLAYER.animFrame;
        weaponSetPlayerAnimA(o);
        AnimJump(&PLAYER, 0);
        if ((TICK_COUNT & 0xf) == 0) {
            SfxPlay2(3, 6);
        }
        AnimJump(&PLAYER, (PLAYER_EXT->w22 / 3) & 3);
        o->animFrame = PLAYER.animFrame;
        k = o->animFrame + o->animFrame * 2;
        WEAPON_BEND_PARAMS.w0 = 0x10;
        WEAPON_BEND_PARAMS.w2 = 4;
        WEAPON_BEND_PARAMS.w4 = WEAPON_SWING_TABLE[k];
        o->waa += DAT_8007a072[k];
        if (o->waa > 0xff) o->waa -= 0x100;
        if (o->waa < 0) o->waa += 0x100;
        IDX(o, idx);
        if (o->animFrame & 1) a = 0x80 - WEAPON_HEAD_OFFSETS[idx]; else a = WEAPON_HEAD_OFFSETS[idx];
        r = WEAPON_HEAD_OFFSETS[idx + 1];
        o->velX = PLAYER.h->p.whole + MulCos((unsigned char)a, r);
        o->velY = PLAYER.y.p.whole + MulNegSinScaled((unsigned char)a, r);
        weaponCalcBentOffset(&WEAPON_BEND_PARAMS, o->waa, &a, &r);
        o->h->p.whole = o->velX + a;
        o->y.p.whole = o->velY + r;
        if ((PAD_PRESSED[0] & BUTTON_MASK_C) == 0 || PLAYER_STATE != 1 || DAT_800a60dc != 0 || DAT_8009c93f != 0) {
            DAT_800a60fe = 0;
            PLAYER_EXT->b0 = 1;
            PLAYER_EXT->w22 = 0;
            o->state = 0;
        }
        PLAYER_EXT->w22++;
        break;
    }
    { char pady[16]; { char padz[16]; } }
    if (o->w22 != 0 && --o->w22 <= 0) o->active = 1;
    if (o->b6a != 0) {
        o->b6a = 0;
        o->w22 = 5;
    }
}
#elif defined(VERSION_BETA_980203)
// Beta version of PAL main0 80033B44 (weapon5to7Swing.c): PAL C of src/weapon5to7Swing.c (weapon5to7Swing, twin score 1.057), edited (tools/jp_autofix.py edits) [-O2 -G0] (tools/demo_sweep.py)
/* Case 1 tail: x/y as block-local ints declared inside each branch (separate pseudos, compare cross-jumped). Debt: frame pad block at the end. */
/* Pad: the 8-B frame chunks are combine USEs of dead pseudos (sll-16/li -65536 folded away, cc1 -dc); type brute force, compound/short-temp forms, inline vs macro, cast/& forms did not add 16 B without changing code. */
#include "TOBJ.H"
typedef struct V2 { short x, y; } V2;
typedef struct {
    unsigned char b0; char p1[6]; unsigned char b7; char p8[0x22 - 8];
    unsigned short w22; char p24[4]; unsigned short w28, w2a; char p2c[2]; unsigned short w2e;
} P;
typedef struct { short w0, w2, w4; } D600;
extern P *PLAYER_EXT;
extern TObj PLAYER;
extern unsigned char DAT_800a60d5[];
extern unsigned char DAT_800a60d6[];
extern unsigned char *GRABBED_OBJECT;
extern D600 WEAPON_BEND_PARAMS;
extern unsigned short WEAPON_HEAD_OFFSETS[];
extern unsigned short WEAPON_SWING_TABLE[];
extern short DAT_8007a072[];
extern unsigned char GAME_EQUIPPED_WEAPON[];
extern volatile unsigned short PAD_PRESSED[];
extern unsigned short BUTTON_MASK_C;
extern unsigned short TICK_COUNT;
extern unsigned char PLAYER_STATE, DAT_800a60dc, DAT_800a60e4, DAT_800a60fe, DAT_800a60ff;
extern unsigned char DAT_8009c93f, DAT_8009c990;
extern short MulCos(int, int);
extern short MulNegSinScaled(int, int);
extern void SfxPlay(int);
extern void SfxPlay2(int, int);
extern void weaponSetPlayerAnimA(TObj *);
extern void AnimJump(TObj *, int);
extern int AnimAdvance(TObj *);
extern void spawnWeaponTrailObjects(int, TObj *);
extern void weapon5to7StartSpin(TObj *);
extern short weaponFindNearestTarget(TObj *);
extern short weapon5to7HitWall(TObj *);
extern void ObjApplyVelocity(TObj *);
extern short angleBetweenPoints(V2, V2);
extern void weapon5to7UpdatePlayerStep(TObj *);
extern void startPadVibration(int, int, int, int);
extern void weaponCalcBentOffset(D600 *, int, short *, short *);

/* Gets the angle towards the player. */
static __inline__ short dir(TObj *o)
{
    V2 b, a;
    a.x = o->h->p.whole;
    a.y = o->y.p.whole;
    b.x = PLAYER.h->p.whole;
    b.y = PLAYER.y.p.whole;
    return angleBetweenPoints(a, b);
}
#define DIR dir

/* Checks if the player is near enough to the object. */
static __inline__ short near(TObj *o, int d, int w)
{
    if ((unsigned short)(PLAYER.h->p.whole - o->h->p.whole + d) > w) return 0;
    if ((unsigned short)(PLAYER.y.p.whole - o->y.p.whole + d) > w) return 0;
    return 1;
}

#define SPIN(o) \
    { if ((o)->animFrame & 1) (o)->d88 = ((o)->d88 + 0x300) & 0xfff; else (o)->d88 = ((o)->d88 - 0x300) & 0xfff; }

#define IDX(o, idx) \
    idx = (o)->step * 6; \
    switch ((o)->animFrame) { \
    case 0: case 1: case 2: case 3: break; \
    case 4: case 5: idx += 2; break; \
    case 6: case 7: idx += 4; break; \
    }

/* State machine of weapon types 5 to 7: throw, flight towards the nearest target and return. */
void weapon5to7Swing(TObj *o)
{
    V2 vb, va;
    short a, r;
    short idx;
    short k;
    short s;
    int f;
    unsigned short w;
    unsigned char c;
    unsigned short cc;
    unsigned char *q;
    P *p;

    switch (o->state) {
    case 0:
        p = PLAYER_EXT;
        o->animFrame = PLAYER.animFrame;
        DAT_800a60d5[0] = 1;
        p->b7 = o->animFrame;
        k = DAT_8007a072[(short)(o->animFrame + o->animFrame * 2) + 1];
        o->active = 2;
        o->waa = k;
        *(unsigned short *)((char *)PLAYER_EXT + 0x22) = 0;
        WEAPON_BEND_PARAMS.w2 = 0;
        o->wa8 = 0;
        o->w74 = 0;
        o->b6b = 0;
        c = DAT_800a60d6[0];
        o->b6b = c;
        switch (c) {
        case 4:
            q = GRABBED_OBJECT;
            k = *q;
            o->w74 = k;
            *q = 2;
            goto set94;
        case 7:
            p = (P *)GRABBED_OBJECT;
            o->w74 = p->b0;
            p->b0 = 5;
        set94:
            o->d94 = (int)GRABBED_OBJECT;
            break;
        }
        IDX(o, idx);
        if (o->animFrame & 1) a = 0xa0 - WEAPON_HEAD_OFFSETS[idx]; else a = WEAPON_HEAD_OFFSETS[idx] - 0x20;
        r = WEAPON_HEAD_OFFSETS[idx + 1];
        o->velX = PLAYER.h->p.whole + MulCos((unsigned char)a, r);
        o->velY = PLAYER.y.p.whole + MulNegSinScaled((unsigned char)a, r);
        o->h->p.whole = o->velX + MulCos(((unsigned short)o->waa + 0x80) & 0xff, 0x10);
        o->y.p.whole = o->velY + MulNegSinScaled(((unsigned short)o->waa + 0x80) & 0xff, 0x10);
        o->d->p.whole = PLAYER.d->p.whole;
        o->ba5 = 1;
        p = PLAYER_EXT;
        o->box0 = 6;
        o->box2 = 6;
        o->box1 = 0xc;
        o->box3 = 0xc;
        f = p->b0;
        switch (f) {
        case 2:
            o->wa8 = 0x1600;
            SfxPlay2(3, 2);
            o->w98 = 1;
            if (GAME_EQUIPPED_WEAPON[0] - 5 == f) o->w98 = 2;
            break;
        case 1:
            o->wa8 = 0x1a00;
            SfxPlay2(3, 8);
            o->w98 = 2;
            break;
        }
        o->velH = MulCos((unsigned char)o->waa, o->wa8);
        o->velV = MulNegSinScaled((unsigned char)o->waa, o->wa8);
        PLAYER_EXT->w28 = 0xffff;
        PLAYER_EXT->w2a = 0xffff;
        weaponSetPlayerAnimA(o);
        AnimJump(&PLAYER, 0);
        o->state++;
        o->waa += 0x80;
        PLAYER_EXT->w2e = 0xffff;
        spawnWeaponTrailObjects(GAME_EQUIPPED_WEAPON[0], o);
        break;
    case 1:
        SPIN(o);
        o->d84 = 0x100;
        o->d8c = 0;
        AnimAdvance(&PLAYER);
        IDX(o, idx);
        if (o->animFrame & 1) a = 0xa0 - WEAPON_HEAD_OFFSETS[idx]; else a = WEAPON_HEAD_OFFSETS[idx] - 0x20;
        r = WEAPON_HEAD_OFFSETS[idx + 1];
        o->velX = PLAYER.h->p.whole + MulCos((unsigned char)a, r);
        o->velY = PLAYER.y.p.whole + MulNegSinScaled((unsigned char)a, r);
        o->h->p.whole = o->velX + MulCos((unsigned char)o->waa, 0x10);
        o->y.p.whole = o->velY + MulNegSinScaled((unsigned char)o->waa, 0x10);
        k = o->animFrame + o->animFrame * 2;
        o->waa += DAT_8007a072[k];
        if (o->animFrame & 1) {
            int x = (short)o->waa, y = DAT_8007a072[k + 1] + 0x40;
            if (x < y) weapon5to7StartSpin(o);
        } else {
            int y = (short)o->waa, x = DAT_8007a072[k + 1] + 0xc0;
            if (x < y) weapon5to7StartSpin(o);
        }
        break;
    case 2:
        if (o->w7a > 0 && --o->w7a <= 0) o->active = 1;
        SPIN(o);
        o->d84 = (o->d84 - 0x80) & 0xfff;
        {
            int w, cc, g;
            if (o->animFrame & 1) {
                cc = (unsigned short)o->wac;
                w = ((unsigned short)o->waa - 2) & 0xff;
                o->waa = w;
                w = w < cc;
            } else {
                cc = (unsigned short)o->wac;
                w = ((unsigned short)o->waa + 2) & 0xff;
                o->waa = w;
                w = cc < w;
            }
            if (w) o->waa = cc & 0xff;
        }
        if (--o->timer <= 0) {
            short g;
            o->timer = 5;
            g = 0;
            switch (weaponFindNearestTarget(o)) {
            case 0:
            case 1:
                o->timer = 5;
                break;
            case 2:
                o->timer = 5;
                g = 1;
                break;
            }
            o->state = g ? 3 : 2;
        }
        if (weapon5to7HitWall(o) == 0) break;
        if (o->animFrame & 1)
            o->waa = (o->waa - 0x40) & 0xff;
        else
            o->waa = (o->waa + 0x40) & 0xff;
        o->state = 4;
        o->timer = 0;
        PLAYER_EXT->w2e = 0xff;
        break;
    case 3:
        if (o->w7a > 0 && --o->w7a <= 0) o->active = 1;
        SPIN(o);
        o->d84 = (o->d84 - 0x80) & 0xfff;
        {
            int w, cc, g;
            if (o->animFrame & 1) {
                cc = (unsigned short)o->wac;
                w = ((unsigned short)o->waa + 2) & 0xff;
                o->waa = w;
                w = cc < w;
            } else {
                cc = (unsigned short)o->wac;
                w = ((unsigned short)o->waa - 2) & 0xff;
                o->waa = w;
                w = w < cc;
            }
            if (w) o->waa = cc & 0xff;
        }
        if (--o->timer <= 0) {
            short g;
            o->timer = 5;
            g = 0;
            switch (weaponFindNearestTarget(o)) {
            case 0:
            case 1:
                o->timer = 5;
                break;
            case 2:
                o->timer = 5;
                g = 1;
                break;
            }
            o->state = g ? 3 : 2;
        }
        if (weapon5to7HitWall(o) == 0) break;
        if (o->animFrame & 1)
            o->waa = (o->waa + 0x40) & 0xff;
        else
            o->waa = (o->waa - 0x40) & 0xff;
        o->state = 4;
        o->timer = 0;
        PLAYER_EXT->w2e = 0xff;
        break;
    case 4:
        SPIN(o);
        o->d84 = (o->d84 - 0x80) & 0xfff;
        if (--o->timer <= 0) {
            s = DIR(o);
            o->timer = 2;
            o->wac = (s - o->waa) & 0xff;
        }
        if ((unsigned short)o->wac < 0x80)
            o->waa = (o->waa + 10) & 0xff;
        else
            o->waa = (o->waa - 10) & 0xff;
        o->wa8 += 0x80;
        if (o->wa8 > 0x1a00) o->wa8 = 0x1a00;
        o->velH = MulCos(o->waa, o->wa8);
        o->velV = MulNegSinScaled(o->waa, o->wa8);
        ObjApplyVelocity(o);
        if (near(o, 0x20, 0x40)) {
            o->wa8 = 0x1a00;
            o->state = 6;
        }
        break;
    case 6:
        o->waa = DIR(o);
        SPIN(o);
        o->d84 = (o->d84 - 0x80) & 0xfff;
        o->velH = MulCos((unsigned char)o->waa, o->wa8);
        o->velV = MulNegSinScaled((unsigned char)o->waa, o->wa8);
        ObjApplyVelocity(o);
        if (near(o, 0x10, 0x20)) {
            unsigned int m;
            o->ba5 = 0;
            DAT_800a60d5[0] = 0;
            o->waa = (o->waa - 0x40) & 0xff;
            o->state++;
            m = GAME_EQUIPPED_WEAPON[0] - 5;
            if (o->b6b == 7) {
                *(unsigned char *)o->d94 = o->w74;
                o->b6b = 0;
            }
            if (o->b6b == 4 && ((unsigned char *)o->d94)[2] == 0x1d) {
                *(unsigned char *)o->d94 = o->w74;
                o->b6b = 0;
            }
            if ((PAD_PRESSED[0] & BUTTON_MASK_C) == 0 || PLAYER_STATE != 1 || DAT_800a60dc != 0 ||
                DAT_800a60e4 >= 2 || DAT_800a60fe != 0 || DAT_8009c93f != 0 || m >= 4 ||
                (unsigned char)(DAT_8009c990 - 1) < 2 || DAT_800a60ff != 0) {
                o->b04 = 2;
                o->step = 0;
                o->state = 0;
            } else {
                weapon5to7UpdatePlayerStep(o);
            }
        }
        break;
    case 7:
        SPIN(o);
        o->d8c = 0;
        o->d84 = 0x200;
        o->animFrame = PLAYER.animFrame;
        weaponSetPlayerAnimA(o);
        AnimJump(&PLAYER, 0);
        if ((TICK_COUNT & 0xf) == 0) {
            SfxPlay(3);
        }
        AnimJump(&PLAYER, (PLAYER_EXT->w22 >> 2) & 3);
        k = o->animFrame + o->animFrame * 2;
        WEAPON_BEND_PARAMS.w0 = 10;
        WEAPON_BEND_PARAMS.w2 = 2;
        WEAPON_BEND_PARAMS.w4 = WEAPON_SWING_TABLE[k];
        o->waa += DAT_8007a072[k];
        if (o->waa > 0xff) o->waa -= 0x100;
        if (o->waa < 0) o->waa += 0x100;
        IDX(o, idx);
        if (o->animFrame & 1) a = 0x80 - WEAPON_HEAD_OFFSETS[idx]; else a = WEAPON_HEAD_OFFSETS[idx];
        r = WEAPON_HEAD_OFFSETS[idx + 1];
        o->velX = PLAYER.h->p.whole + MulCos((unsigned char)a, r);
        o->velY = PLAYER.y.p.whole + MulNegSinScaled((unsigned char)a, r);
        weaponCalcBentOffset(&WEAPON_BEND_PARAMS, o->waa, &a, &r);
        o->h->p.whole = o->velX + a;
        o->y.p.whole = o->velY + r;
        if ((PAD_PRESSED[0] & BUTTON_MASK_C) == 0 || PLAYER_STATE != 1 || DAT_800a60dc != 0 || DAT_8009c93f != 0) {
            DAT_800a60fe = 0;
            PLAYER_EXT->b0 = 2;
            PLAYER_EXT->w22 = 0;
            o->state = 0;
        } else {
            PLAYER_EXT->w22++;
        }
        if (PLAYER_EXT->w22 > 0x3c) {
            PLAYER_EXT->w22 = 0;
            o->state++;
        }
        break;
    case 8:
        SPIN(o);
        o->d8c = 0;
        o->d84 = 0x200;
        o->animFrame = PLAYER.animFrame;
        weaponSetPlayerAnimA(o);
        AnimJump(&PLAYER, 0);
        if ((TICK_COUNT & 0xf) == 0) {
            SfxPlay2(3, 6);
        }
        AnimJump(&PLAYER, (PLAYER_EXT->w22 / 3) & 3);
        o->animFrame = PLAYER.animFrame;
        k = o->animFrame + o->animFrame * 2;
        WEAPON_BEND_PARAMS.w0 = 0x10;
        WEAPON_BEND_PARAMS.w2 = 4;
        WEAPON_BEND_PARAMS.w4 = WEAPON_SWING_TABLE[k];
        o->waa += DAT_8007a072[k];
        if (o->waa > 0xff) o->waa -= 0x100;
        if (o->waa < 0) o->waa += 0x100;
        IDX(o, idx);
        if (o->animFrame & 1) a = 0x80 - WEAPON_HEAD_OFFSETS[idx]; else a = WEAPON_HEAD_OFFSETS[idx];
        r = WEAPON_HEAD_OFFSETS[idx + 1];
        o->velX = PLAYER.h->p.whole + MulCos((unsigned char)a, r);
        o->velY = PLAYER.y.p.whole + MulNegSinScaled((unsigned char)a, r);
        weaponCalcBentOffset(&WEAPON_BEND_PARAMS, o->waa, &a, &r);
        o->h->p.whole = o->velX + a;
        o->y.p.whole = o->velY + r;
        if ((PAD_PRESSED[0] & BUTTON_MASK_C) == 0 || PLAYER_STATE != 1 || DAT_800a60dc != 0 || DAT_8009c93f != 0) {
            DAT_800a60fe = 0;
            PLAYER_EXT->b0 = 1;
            PLAYER_EXT->w22 = 0;
            o->state = 0;
        }
        PLAYER_EXT->w22++;
        break;
    }
    { char pady[16]; { char padz[16]; } }
    if (o->w22 != 0 && --o->w22 <= 0) o->active = 1;
    if (o->b6a != 0) {
        o->b6a = 0;
        o->w22 = 5;
    }
}
#else
/* Case 1 tail: x/y as block-local ints declared inside each branch (separate pseudos, compare cross-jumped). Debt: frame pad block at the end. */
/* Pad: the 8-B frame chunks are combine USEs of dead pseudos (sll-16/li -65536 folded away, cc1 -dc); type brute force, compound/short-temp forms, inline vs macro, cast/& forms did not add 16 B without changing code. */
#include "TOBJ.H"
typedef struct V2 { short x, y; } V2;
typedef struct {
    unsigned char b0; char p1[6]; unsigned char b7; char p8[0x22 - 8];
    unsigned short w22; char p24[4]; unsigned short w28, w2a; char p2c[2]; unsigned short w2e;
} P;
typedef struct { short w0, w2, w4; } D600;
extern P *PLAYER_EXT;
extern TObj PLAYER;
extern unsigned char DAT_800a60d5[];
extern unsigned char DAT_800a60d6[];
extern unsigned char *GRABBED_OBJECT;
extern D600 WEAPON_BEND_PARAMS;
extern unsigned short WEAPON_HEAD_OFFSETS[];
extern unsigned short WEAPON_SWING_TABLE[];
extern short DAT_8007a072[];
extern unsigned char GAME_EQUIPPED_WEAPON[];
extern volatile unsigned short PAD_PRESSED[];
extern unsigned short BUTTON_MASK_C;
extern unsigned short TICK_COUNT;
extern unsigned char PLAYER_STATE, DAT_800a60dc, DAT_800a60e4, DAT_800a60fe, DAT_800a60ff;
extern unsigned char DAT_8009c93f, DAT_8009c990;
extern short MulCos(int, int);
extern short MulNegSinScaled(int, int);
extern void SfxPlay(int);
extern void SfxPlay2(int, int);
extern void weaponSetPlayerAnimA(TObj *);
extern void AnimJump(TObj *, int);
extern int AnimAdvance(TObj *);
extern void spawnWeaponTrailObjects(int, TObj *);
extern void weapon5to7StartSpin(TObj *);
extern short weaponFindNearestTarget(TObj *);
extern short weapon5to7HitWall(TObj *);
extern void ObjApplyVelocity(TObj *);
extern short angleBetweenPoints(V2, V2);
extern void weapon5to7UpdatePlayerStep(TObj *);
extern void startPadVibration(int, int, int, int);
extern void weaponCalcBentOffset(D600 *, int, short *, short *);

/* Gets the angle towards the player. */
static __inline__ short dir(TObj *o)
{
    V2 b, a;
    a.x = o->h->p.whole;
    a.y = o->y.p.whole;
    b.x = PLAYER.h->p.whole;
    b.y = PLAYER.y.p.whole;
    return angleBetweenPoints(a, b);
}
#define DIR dir

/* Checks if the player is near enough to the object. */
static __inline__ short near(TObj *o, int d, int w)
{
    if ((unsigned short)(PLAYER.h->p.whole - o->h->p.whole + d) > w) return 0;
    if ((unsigned short)(PLAYER.y.p.whole - o->y.p.whole + d) > w) return 0;
    return 1;
}

#define SPIN(o) \
    { if ((o)->animFrame & 1) (o)->d88 = ((o)->d88 + 0x300) & 0xfff; else (o)->d88 = ((o)->d88 - 0x300) & 0xfff; }

#define IDX(o, idx) \
    idx = (o)->step * 6; \
    switch ((o)->animFrame) { \
    case 0: case 1: case 2: case 3: break; \
    case 4: case 5: idx += 2; break; \
    case 6: case 7: idx += 4; break; \
    }

/* State machine of weapon types 5 to 7: throw, flight towards the nearest target and return. */
void weapon5to7Swing(TObj *o)
{
    V2 vb, va;
    short a, r;
    short idx;
    short k;
    short s;
    int f;
    unsigned short w;
    unsigned char c;
    unsigned short cc;
    unsigned char *q;
    P *p;

    switch (o->state) {
    case 0:
        p = PLAYER_EXT;
        o->animFrame = PLAYER.animFrame;
        DAT_800a60d5[0] = 1;
        p->b7 = o->animFrame;
        k = DAT_8007a072[(short)(o->animFrame + o->animFrame * 2) + 1];
        o->active = 2;
        o->waa = k;
        *(unsigned short *)((char *)PLAYER_EXT + 0x22) = 0;
        WEAPON_BEND_PARAMS.w2 = 0;
        o->wa8 = 0;
        o->w74 = 0;
        o->b6b = 0;
        c = DAT_800a60d6[0];
        o->b6b = c;
        switch (c) {
        case 4:
            q = GRABBED_OBJECT;
            k = *q;
            o->w74 = k;
            *q = 2;
            goto set94;
        case 7:
            p = (P *)GRABBED_OBJECT;
            o->w74 = p->b0;
            p->b0 = 5;
        set94:
            o->d94 = (int)GRABBED_OBJECT;
            break;
        }
        IDX(o, idx);
        if (o->animFrame & 1) a = 0xa0 - WEAPON_HEAD_OFFSETS[idx]; else a = WEAPON_HEAD_OFFSETS[idx] - 0x20;
        r = WEAPON_HEAD_OFFSETS[idx + 1];
        o->velX = PLAYER.h->p.whole + MulCos((unsigned char)a, r);
        o->velY = PLAYER.y.p.whole + MulNegSinScaled((unsigned char)a, r);
        o->h->p.whole = o->velX + MulCos(((unsigned short)o->waa + 0x80) & 0xff, 0x10);
        o->y.p.whole = o->velY + MulNegSinScaled(((unsigned short)o->waa + 0x80) & 0xff, 0x10);
        o->d->p.whole = PLAYER.d->p.whole;
        o->ba5 = 1;
        p = PLAYER_EXT;
        o->box0 = 6;
        o->box2 = 6;
        o->box1 = 0xc;
        o->box3 = 0xc;
        f = p->b0;
        switch (f) {
        case 2:
            o->wa8 = 0x1600;
            SfxPlay2(3, 2);
            o->w98 = 1;
            if (GAME_EQUIPPED_WEAPON[0] - 5 == f) o->w98 = 2;
            break;
        case 1:
            o->wa8 = 0x1a00;
            SfxPlay2(3, 8);
            o->w98 = 2;
            break;
        }
        o->velH = MulCos((unsigned char)o->waa, o->wa8);
        o->velV = MulNegSinScaled((unsigned char)o->waa, o->wa8);
        PLAYER_EXT->w28 = 0xffff;
        PLAYER_EXT->w2a = 0xffff;
        weaponSetPlayerAnimA(o);
        AnimJump(&PLAYER, 0);
        o->state++;
        o->waa += 0x80;
        PLAYER_EXT->w2e = 0xffff;
        spawnWeaponTrailObjects(GAME_EQUIPPED_WEAPON[0], o);
        break;
    case 1:
        SPIN(o);
        o->d84 = 0x100;
        o->d8c = 0;
        AnimAdvance(&PLAYER);
        IDX(o, idx);
        if (o->animFrame & 1) a = 0xa0 - WEAPON_HEAD_OFFSETS[idx]; else a = WEAPON_HEAD_OFFSETS[idx] - 0x20;
        r = WEAPON_HEAD_OFFSETS[idx + 1];
        o->velX = PLAYER.h->p.whole + MulCos((unsigned char)a, r);
        o->velY = PLAYER.y.p.whole + MulNegSinScaled((unsigned char)a, r);
        o->h->p.whole = o->velX + MulCos((unsigned char)o->waa, 0x10);
        o->y.p.whole = o->velY + MulNegSinScaled((unsigned char)o->waa, 0x10);
        k = o->animFrame + o->animFrame * 2;
        o->waa += DAT_8007a072[k];
        if (o->animFrame & 1) {
            int x = (short)o->waa, y = DAT_8007a072[k + 1] + 0x40;
            if (x < y) weapon5to7StartSpin(o);
        } else {
            int y = (short)o->waa, x = DAT_8007a072[k + 1] + 0xc0;
            if (x < y) weapon5to7StartSpin(o);
        }
        break;
    case 2:
        if (o->w7a > 0 && --o->w7a <= 0) o->active = 1;
        SPIN(o);
        o->d84 = (o->d84 - 0x80) & 0xfff;
        {
            int w, cc, g;
            if (o->animFrame & 1) {
                cc = (unsigned short)o->wac;
                w = ((unsigned short)o->waa - 2) & 0xff;
                o->waa = w;
                w = w < cc;
            } else {
                cc = (unsigned short)o->wac;
                w = ((unsigned short)o->waa + 2) & 0xff;
                o->waa = w;
                w = cc < w;
            }
            if (w) o->waa = cc & 0xff;
        }
        if (--o->timer <= 0) {
            short g;
            o->timer = 5;
            g = 0;
            switch (weaponFindNearestTarget(o)) {
            case 0:
            case 1:
                o->timer = 5;
                break;
            case 2:
                o->timer = 5;
                g = 1;
                break;
            }
            o->state = g ? 3 : 2;
        }
        if (weapon5to7HitWall(o) == 0) break;
        if (o->animFrame & 1)
            o->waa = (o->waa - 0x40) & 0xff;
        else
            o->waa = (o->waa + 0x40) & 0xff;
        o->state = 4;
        o->timer = 0;
        PLAYER_EXT->w2e = 0xff;
        break;
    case 3:
        if (o->w7a > 0 && --o->w7a <= 0) o->active = 1;
        SPIN(o);
        o->d84 = (o->d84 - 0x80) & 0xfff;
        {
            int w, cc, g;
            if (o->animFrame & 1) {
                cc = (unsigned short)o->wac;
                w = ((unsigned short)o->waa + 2) & 0xff;
                o->waa = w;
                w = cc < w;
            } else {
                cc = (unsigned short)o->wac;
                w = ((unsigned short)o->waa - 2) & 0xff;
                o->waa = w;
                w = w < cc;
            }
            if (w) o->waa = cc & 0xff;
        }
        if (--o->timer <= 0) {
            short g;
            o->timer = 5;
            g = 0;
            switch (weaponFindNearestTarget(o)) {
            case 0:
            case 1:
                o->timer = 5;
                break;
            case 2:
                o->timer = 5;
                g = 1;
                break;
            }
            o->state = g ? 3 : 2;
        }
        if (weapon5to7HitWall(o) == 0) break;
        if (o->animFrame & 1)
            o->waa = (o->waa + 0x40) & 0xff;
        else
            o->waa = (o->waa - 0x40) & 0xff;
        o->state = 4;
        o->timer = 0;
        PLAYER_EXT->w2e = 0xff;
        break;
    case 4:
        SPIN(o);
        o->d84 = (o->d84 - 0x80) & 0xfff;
        if (--o->timer <= 0) {
            s = DIR(o);
            o->timer = 2;
            o->wac = (s - o->waa) & 0xff;
        }
        if ((unsigned short)o->wac < 0x80)
            o->waa = (o->waa + 10) & 0xff;
        else
            o->waa = (o->waa - 10) & 0xff;
        o->wa8 += 0x80;
        if (o->wa8 > 0x1a00) o->wa8 = 0x1a00;
        o->velH = MulCos(o->waa, o->wa8);
        o->velV = MulNegSinScaled(o->waa, o->wa8);
        ObjApplyVelocity(o);
        if (near(o, 0x20, 0x40)) {
            o->wa8 = 0x1a00;
            o->state = 6;
        }
        break;
    case 6:
        o->waa = DIR(o);
        SPIN(o);
        o->d84 = (o->d84 - 0x80) & 0xfff;
        o->velH = MulCos((unsigned char)o->waa, o->wa8);
        o->velV = MulNegSinScaled((unsigned char)o->waa, o->wa8);
        ObjApplyVelocity(o);
        if (near(o, 0x10, 0x20)) {
            unsigned int m;
            o->ba5 = 0;
            DAT_800a60d5[0] = 0;
            o->waa = (o->waa - 0x40) & 0xff;
            o->state++;
            m = GAME_EQUIPPED_WEAPON[0] - 5;
            if (o->b6b == 7) {
                *(unsigned char *)o->d94 = o->w74;
                o->b6b = 0;
            }
            if (o->b6b == 4 && ((unsigned char *)o->d94)[2] == 0x1d) {
                *(unsigned char *)o->d94 = o->w74;
                o->b6b = 0;
            }
            if ((PAD_PRESSED[0] & BUTTON_MASK_C) == 0 || PLAYER_STATE != 1 || DAT_800a60dc != 0 ||
                DAT_800a60e4 >= 2 || DAT_800a60fe != 0 || DAT_8009c93f != 0 || m >= 4 ||
                (unsigned char)(DAT_8009c990 - 1) < 2 || DAT_800a60ff != 0) {
                o->b04 = 2;
                o->step = 0;
                o->state = 0;
            } else {
                weapon5to7UpdatePlayerStep(o);
            }
        }
        break;
    case 7:
        SPIN(o);
        o->d8c = 0;
        o->d84 = 0x200;
        o->animFrame = PLAYER.animFrame;
        weaponSetPlayerAnimA(o);
        AnimJump(&PLAYER, 0);
        if ((TICK_COUNT & 0xf) == 0) {
            startPadVibration(0, 0, 0xc0, 2);
            SfxPlay(3);
        }
        AnimJump(&PLAYER, (PLAYER_EXT->w22 >> 2) & 3);
        k = o->animFrame + o->animFrame * 2;
        WEAPON_BEND_PARAMS.w0 = 10;
        WEAPON_BEND_PARAMS.w2 = 2;
        WEAPON_BEND_PARAMS.w4 = WEAPON_SWING_TABLE[k];
        o->waa += DAT_8007a072[k];
        if (o->waa > 0xff) o->waa -= 0x100;
        if (o->waa < 0) o->waa += 0x100;
        IDX(o, idx);
        if (o->animFrame & 1) a = 0x80 - WEAPON_HEAD_OFFSETS[idx]; else a = WEAPON_HEAD_OFFSETS[idx];
        r = WEAPON_HEAD_OFFSETS[idx + 1];
        o->velX = PLAYER.h->p.whole + MulCos((unsigned char)a, r);
        o->velY = PLAYER.y.p.whole + MulNegSinScaled((unsigned char)a, r);
        weaponCalcBentOffset(&WEAPON_BEND_PARAMS, o->waa, &a, &r);
        o->h->p.whole = o->velX + a;
        o->y.p.whole = o->velY + r;
        if ((PAD_PRESSED[0] & BUTTON_MASK_C) == 0 || PLAYER_STATE != 1 || DAT_800a60dc != 0 || DAT_8009c93f != 0) {
            DAT_800a60fe = 0;
            PLAYER_EXT->b0 = 2;
            PLAYER_EXT->w22 = 0;
            o->state = 0;
        } else {
            PLAYER_EXT->w22++;
        }
        if (PLAYER_EXT->w22 > 0x3c) {
            PLAYER_EXT->w22 = 0;
            o->state++;
        }
        break;
    case 8:
        SPIN(o);
        o->d8c = 0;
        o->d84 = 0x200;
        o->animFrame = PLAYER.animFrame;
        weaponSetPlayerAnimA(o);
        AnimJump(&PLAYER, 0);
        if ((TICK_COUNT & 0xf) == 0) {
            startPadVibration(0, 0, 0xff, 2);
            SfxPlay2(3, 6);
        }
        AnimJump(&PLAYER, (PLAYER_EXT->w22 / 3) & 3);
        o->animFrame = PLAYER.animFrame;
        k = o->animFrame + o->animFrame * 2;
        WEAPON_BEND_PARAMS.w0 = 0x10;
        WEAPON_BEND_PARAMS.w2 = 4;
        WEAPON_BEND_PARAMS.w4 = WEAPON_SWING_TABLE[k];
        o->waa += DAT_8007a072[k];
        if (o->waa > 0xff) o->waa -= 0x100;
        if (o->waa < 0) o->waa += 0x100;
        IDX(o, idx);
        if (o->animFrame & 1) a = 0x80 - WEAPON_HEAD_OFFSETS[idx]; else a = WEAPON_HEAD_OFFSETS[idx];
        r = WEAPON_HEAD_OFFSETS[idx + 1];
        o->velX = PLAYER.h->p.whole + MulCos((unsigned char)a, r);
        o->velY = PLAYER.y.p.whole + MulNegSinScaled((unsigned char)a, r);
        weaponCalcBentOffset(&WEAPON_BEND_PARAMS, o->waa, &a, &r);
        o->h->p.whole = o->velX + a;
        o->y.p.whole = o->velY + r;
        if ((PAD_PRESSED[0] & BUTTON_MASK_C) == 0 || PLAYER_STATE != 1 || DAT_800a60dc != 0 || DAT_8009c93f != 0) {
            DAT_800a60fe = 0;
            PLAYER_EXT->b0 = 1;
            PLAYER_EXT->w22 = 0;
            o->state = 0;
        }
        PLAYER_EXT->w22++;
        break;
    }
    { char pady[16]; { char padz[16]; } }
    if (o->w22 != 0 && --o->w22 <= 0) o->active = 1;
    if (o->b6a != 0) {
        o->b6a = 0;
        o->w22 = 5;
    }
}
#endif
