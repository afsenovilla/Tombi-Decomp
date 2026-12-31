// FUNC 8002f960 616 MAIN0
// MATCHING 8002f960 616
// VERSION SLPS_01144 slps01144 80030A68 628
// VERSION BETA_980203 beta980203 80032240 628
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"
typedef struct { void **p; int a, b; } E12;
extern E12 PLAYER_EFFECT_4E_ANIM_TABLE[];
extern unsigned short TICK_COUNT;
extern unsigned char PLAYER_VISIBLE, PLAYER_DRAW_DEPTH[], DAT_800a60a1[], DAT_800a6104[];
extern Fix16 *PLAYER_H, *PLAYER_D;
extern unsigned short PLAYER_Y;
extern unsigned char D_800A7B78;
extern short D_800A7C48[];
extern void AnimLoadDuration(TObj *);
extern void startPadVibration(int, int, int, int);
extern void AnimAdvance(TObj *);
extern int MulCos(int, int);
extern int MulNegSinScaled(int, int);

/* Type 0x4E effect, third variant: three pieces that turn around the player. */
void func_80030A68(TObj *o)
{
    int t;
    unsigned int u, w;
    unsigned char v;
    switch (o->state) {
    case 0:
        o->anim = *PLAYER_EFFECT_4E_ANIM_TABLE[o->subtype].p;
        AnimLoadDuration(o);
        o->state++;
        switch (o->b0c) {
        case 0: o->d84 = 0; break;
        case 1: o->d84 = 0x56; break;
        case 2: o->d84 = 0xab; break;
        }
        o->timer = 0x31;
        o->d88 = 0;
        break;
    case 1:
        AnimAdvance(o);
        o->visible = PLAYER_VISIBLE;
        o->h->p.whole = PLAYER_H->p.whole + MulCos((short)o->d84, (short)o->d88);
        if (o->b0c)
        {
            t = MulNegSinScaled((short)o->d84, 8) + 8;
            o->y.p.whole = PLAYER_Y + t;
        }
        else
        {
            t = MulNegSinScaled((short)o->d84, 8) + 0x18;
            o->y.p.whole = PLAYER_Y + t;
        }
        o->d->p.whole = PLAYER_D->p.whole + MulNegSinScaled((short)o->d84, (short)o->d88);
        o->d84 = (o->d84 + 0x10) & 0xff;
        o->d88 += o->d88 < 0xc;
        o->b0f = PLAYER_DRAW_DEPTH[0];
        if (DAT_800a60a1[0])
            o->timer = 0;
        if (--o->timer <= 0) {
            if (D_800A7C48[0] > 0) D_800A7B78 = 3; else D_800A7B78 = 1;
            DAT_800a6104[0] = 3;
            o->timer = 0;
            v = o->b6b;
            if (v) v -= 2; else v = 0;
            o->b6b = v;
            if ((unsigned char)v == 0)
                o->b04 = 2;
        } else {
            u = o->b6b;
            if (u >= 0x7f)
                w = u;
            else
                w = u + 8;
            o->b6b = w;
        }
        break;
    }
}
#elif defined(VERSION_BETA_980203)
// Beta version of PAL main0 8002F960 (playerEffect4EStepD.c): JP C of src/playerEffect4EStepD.c (func_80030A68_slps01144) (1.000 masked) [-O2 -G0] (tools/demo_sweep.py)
#include "TOBJ.H"
typedef struct { void **p; int a, b; } E12;
extern E12 PLAYER_EFFECT_4E_ANIM_TABLE[];
extern unsigned short TICK_COUNT;
extern unsigned char PLAYER_VISIBLE, PLAYER_DRAW_DEPTH[], DAT_800a60a1[], DAT_800a6104[];
extern Fix16 *PLAYER_H, *PLAYER_D;
extern unsigned short PLAYER_Y;
extern unsigned char D_800A7B78;
extern short D_800A7C48[];
extern void AnimLoadDuration(TObj *);
extern void startPadVibration(int, int, int, int);
extern void AnimAdvance(TObj *);
extern int MulCos(int, int);
extern int MulNegSinScaled(int, int);

/* Type 0x4E effect, third variant: three pieces that turn around the player. */
void func_80030A68(TObj *o)
{
    int t;
    unsigned int u, w;
    unsigned char v;
    switch (o->state) {
    case 0:
        o->anim = *PLAYER_EFFECT_4E_ANIM_TABLE[o->subtype].p;
        AnimLoadDuration(o);
        o->state++;
        switch (o->b0c) {
        case 0: o->d84 = 0; break;
        case 1: o->d84 = 0x56; break;
        case 2: o->d84 = 0xab; break;
        }
        o->timer = 0x31;
        o->d88 = 0;
        break;
    case 1:
        AnimAdvance(o);
        o->visible = PLAYER_VISIBLE;
        o->h->p.whole = PLAYER_H->p.whole + MulCos((short)o->d84, (short)o->d88);
        if (o->b0c)
        {
            t = MulNegSinScaled((short)o->d84, 8) + 8;
            o->y.p.whole = PLAYER_Y + t;
        }
        else
        {
            t = MulNegSinScaled((short)o->d84, 8) + 0x18;
            o->y.p.whole = PLAYER_Y + t;
        }
        o->d->p.whole = PLAYER_D->p.whole + MulNegSinScaled((short)o->d84, (short)o->d88);
        o->d84 = (o->d84 + 0x10) & 0xff;
        o->d88 += o->d88 < 0xc;
        o->b0f = PLAYER_DRAW_DEPTH[0];
        if (DAT_800a60a1[0])
            o->timer = 0;
        if (--o->timer <= 0) {
            if (D_800A7C48[0] > 0) D_800A7B78 = 3; else D_800A7B78 = 1;
            DAT_800a6104[0] = 3;
            o->timer = 0;
            v = o->b6b;
            if (v) v -= 2; else v = 0;
            o->b6b = v;
            if ((unsigned char)v == 0)
                o->b04 = 2;
        } else {
            u = o->b6b;
            if (u >= 0x7f)
                w = u;
            else
                w = u + 8;
            o->b6b = w;
        }
        break;
    }
}
#else
#include "TOBJ.H"
typedef struct { void **p; int a, b; } E12;
extern E12 PLAYER_EFFECT_4E_ANIM_TABLE[];
extern unsigned short TICK_COUNT;
extern unsigned char PLAYER_VISIBLE, PLAYER_DRAW_DEPTH[], DAT_800a60a1[], DAT_800a6104[];
extern Fix16 *PLAYER_H, *PLAYER_D;
extern unsigned short PLAYER_Y;
extern void AnimLoadDuration(TObj *);
extern void startPadVibration(int, int, int, int);
extern void AnimAdvance(TObj *);
extern int MulCos(int, int);
extern int MulNegSinScaled(int, int);

/* Type 0x4E effect, third variant: three pieces that turn around the player. */
void playerEffect4EStepD(TObj *o)
{
    int t;
    unsigned int u, w;
    switch (o->state) {
    case 0:
        o->anim = *PLAYER_EFFECT_4E_ANIM_TABLE[o->subtype].p;
        AnimLoadDuration(o);
        o->state++;
        switch (o->b0c) {
        case 0: o->d84 = 0; break;
        case 1: o->d84 = 0x56; break;
        case 2: o->d84 = 0xab; break;
        }
        o->timer = 0x31;
        o->d88 = 0;
        break;
    case 1:
        if (o->b0c == 0 && !(TICK_COUNT & 3))
            startPadVibration(0, 0, 0xff, 2);
        AnimAdvance(o);
        o->visible = PLAYER_VISIBLE;
        o->h->p.whole = PLAYER_H->p.whole + MulCos((short)o->d84, (short)o->d88);
        if (o->b0c)
        {
            t = MulNegSinScaled((short)o->d84, 8) + 8;
            o->y.p.whole = PLAYER_Y + t;
        }
        else
        {
            t = MulNegSinScaled((short)o->d84, 8) + 0x18;
            o->y.p.whole = PLAYER_Y + t;
        }
        o->d->p.whole = PLAYER_D->p.whole + MulNegSinScaled((short)o->d84, (short)o->d88);
        o->d84 = (o->d84 + 0x10) & 0xff;
        o->d88 += o->d88 < 0xc;
        o->b0f = PLAYER_DRAW_DEPTH[0];
        if (DAT_800a60a1[0])
            o->timer = 0;
        if (--o->timer <= 0) {
            o->timer = 0;
            DAT_800a6104[0] = 3;
            o->b6b = 0;
            o->b04 = 2;
        } else {
            u = o->b6b;
            if (u >= 0x7f)
                w = u;
            else
                w = u + 8;
            o->b6b = w;
        }
        break;
    }
}
#endif
