// FUNC 80132174 1856 X000
// MATCHING 80132174 1856
// VERSION SLPS_01144 x00 80130E14 1856
// VERSION BETA_980203 x00 80135994 1856
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"
typedef struct { TObj o; unsigned short c0, c2, c4, c6, c8, ca, cc, ce, d0; short d2; } E;
#define EX(o) ((E *)(o))
extern unsigned char DAT_8009c942;
extern Fix16 *PLAYER_D;
extern int DAT_1f8002dc;
extern int DAT_1f800350;
extern char SPRITE_UNPACK_BUFFER[];
extern char MOVE_TABLE_0[];
extern char DAT_80077d90[];
extern void *PTR_8013ad38[];
extern void *PTR_8013ad3c[];
extern void *PTR_8013ad44[];
extern void FUN_8001fe6c(TObj *);
extern void FUN_8001fec0(TObj *);
extern unsigned FUN_8001f9e0(void);
extern int FUN_800202b4(TObj *);
extern short FUN_8005e420(int, int);
extern void freeObjectLayer2(TObj *);
extern void redBirdStep0(TObj *);
extern void redBirdStep1(TObj *);
extern void redBirdStep2(TObj *);
extern void redBirdStep3(TObj *);
extern void redBirdStep4(TObj *);
extern void redBirdStep1B(TObj *);
extern void redBirdStep1C(TObj *);
extern short probeCollisionAtDepthB(TObj *, short, short);
extern void applyAnimVelocityXY(TObj *, unsigned short);
extern void applyAnimVelocityX(TObj *, unsigned short);
extern void FUN_8005f290(short *, int, int, int);
extern void unpackSpriteFrame(int, int, char *, int);
extern void loadTIM(char *, int, int, int, int);

/* Unpacks a frame of the bird and uploads it to VRAM. */
static __inline__ void draw(int a, int b)
{
    short r[4];
    r[0] = b * 0x20 + 0x1c0;
    r[1] = 0xa0;
    r[2] = 0x20;
    r[3] = 0x60;
    FUN_8005f290(r, 0, 0, 0);
    unpackSpriteFrame(DAT_1f800350, (short)a, SPRITE_UNPACK_BUFFER, 0xa001c0);
    loadTIM(SPRITE_UNPACK_BUFFER, (short)(b * 0x20 + 0x1c1), 0xa0, 0xe0, 0x1f0);
}

/* Handler of the red bird, which rests, attacks the player and can be bitten. */
void updateRedBird(TObj *o)
{
    int d;

    switch (o->b04) {
    case 0:
        o->box0 = 0x14;
        o->box1 = 0x28;
        o->box2 = 10;
        o->box3 = 0x1e;
        o->active = 1;
        o->w1e = 7;
        o->b0d = 1;
        o->w08 = FUN_8005e420(0xe0, 0x1f0);
        o->b0a = 6;
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        o->wac = 2;
        o->anim = PTR_8013ad38[0];
        FUN_8001fe6c(o);
        o->d3c = DAT_1f8002dc;
        o->movetab = MOVE_TABLE_0;
        o->timer = 1;
        *(signed char *)&o->b0f = -9;
        EX(o)->c4 = 0xffff;
        o->b04++;
        o->b6a = 0;
        o->step = 0;
        o->state = 0;
        o->substep = 0;
        o->wb4 = 0;
        EX(o)->c6 = 0;
        EX(o)->ca = 0;
        *(short *)&o->bbe = o->h->p.whole;
        EX(o)->c0 = o->y.p.whole;
        EX(o)->c2 = o->d->p.whole;
        o->d64 = 0x1000;
        break;
    case 1:
        if (DAT_8009c942 != 0) {
            FUN_800202b4(o);
            break;
        }
        if (o->b9e == 0) {
            switch (o->step) {
            case 0:
                switch (o->state) {
                case 0:
                    redBirdStep0(o);
                    break;
                case 1:
                    redBirdStep1(o);
                    break;
                case 2:
                    redBirdStep2(o);
                    break;
                case 3:
                    redBirdStep3(o);
                    break;
                case 4:
                    redBirdStep4(o);
                    break;
                }
                break;
            case 1:
                redBirdStep1B(o);
                break;
            }
        } else if (o->b9f == 0) {
            short t = o->h->p.whole;
            o->b9f = 0xf;
            EX(o)->d2 = t;
        } else {
            { int r = FUN_8001f9e0(); o->h->p.whole = (short)(EX(o)->d2 - 2) + (r & 3); }
            if (--o->b9f == 0) {
                o->b9e = 0;
                o->h->p.whole = EX(o)->d2;
            }
        }
        if (FUN_800202b4(o))
            EX(o)->ca = 1;
        else
            EX(o)->ca = 0;
        if (PLAYER_D->p.whole >= o->d->p.whole)
            o->w08 = FUN_8005e420(0xe0, 0x1f0);
        else
            o->w08 = FUN_8005e420(0xe0, 0x1f1);
        break;
    case 2:
        if (DAT_8009c942 != 0) {
            FUN_800202b4(o);
            break;
        }
        switch (o->step) {
        case 0:
            switch (o->state) {
            case 0:
                o->timer = 0x78;
                o->w22 = 1;
                o->wac = 3;
                o->anim = PTR_8013ad3c[0];
                FUN_8001fe6c(o);
                o->movetab = DAT_80077d90;
                o->state++;
                break;
            case 1:
                if (--o->timer == 0) {
                    o->wac = 2;
                    o->anim = PTR_8013ad38[0];
                    FUN_8001fe6c(o);
                    o->state++;
                }
                d = 32;
                if (o->animFrame)
                    d = -32;
                if (probeCollisionAtDepthB(o, o->h->p.whole + d, o->y.p.whole + 0x18) == 0) {
                    applyAnimVelocityXY(o, 0);
                    o->w22++;
                }
                break;
            case 2:
                if (*(unsigned short *)&o->wb4 != 0) {
                    if (--o->w22 == 0) {
                        o->active = 1;
                        o->b04 = 1;
                        o->step = 0;
                        o->state = 3;
                        o->substep = 0;
                    }
                    applyAnimVelocityXY(o, 1);
                } else {
                    if (--o->w22 == 0) {
                        o->active = 1;
                        o->b04 = 1;
                        o->step = 0;
                        o->state = 0;
                        o->substep = 0;
                    }
                }
                break;
            }
            if (FUN_800202b4(o)) {
                FUN_8001fec0(o);
                EX(o)->ca = 1;
            } else
                EX(o)->ca = 0;
            break;
        case 1:
            redBirdStep1C(o);
            if (FUN_800202b4(o)) {
                FUN_8001fec0(o);
                EX(o)->ca = 1;
            } else
                EX(o)->ca = 0;
            break;
        case 2:
            switch (o->state) {
            case 0:
                o->b0b = 1;
                o->b0f = 4;
                o->velV = -0x400;
                o->movetab = MOVE_TABLE_0;
                o->wac = 5;
                o->state++;
                o->anim = PTR_8013ad44[0];
                FUN_8001fe6c(o);
                break;
            case 1:
                applyAnimVelocityX(o, 1 - o->animFrame);
                if ((o->velV += 0x40) > 0x400)
                    o->velV = 0x400;
                o->y.raw += o->velV << 8;
                break;
            }
            if (o->animFrame & 1)
                o->d8c = (o->d8c + 0x14) & 0xff;
            else
                o->d8c = (o->d8c - 0x14) & 0xff;
            if (FUN_800202b4(o) == 0)
                o->b04 = 3;
            FUN_8001fec0(o);
            break;
        }
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
    if (EX(o)->ca == 1 && EX(o)->c4 != *(unsigned short *)o->anim) {
        EX(o)->c4 = *(unsigned short *)o->anim;
        EX(o)->c6 ^= 1;
        draw(EX(o)->c4, EX(o)->c6);
    }
}
#elif defined(VERSION_BETA_980203)
// Beta version of PAL x000 80132174 (updateRedBird.c): SLPS_01144 branch of src/updateRedBird.c [-O2 -G0] (tools/demo_sweep.py)
#include "TOBJ.H"
typedef struct { TObj o; unsigned short c0, c2, c4, c6, c8, ca, cc, ce, d0; short d2; } E;
#define EX(o) ((E *)(o))
extern unsigned char DAT_8009c942;
extern Fix16 *PLAYER_D;
extern int DAT_1f8002dc;
extern int DAT_1f800350;
extern char SPRITE_UNPACK_BUFFER[];
extern char MOVE_TABLE_0[];
extern char DAT_80077d90[];
extern void *PTR_8013ad38[];
extern void *PTR_8013ad3c[];
extern void *PTR_8013ad44[];
extern void FUN_8001fe6c(TObj *);
extern void FUN_8001fec0(TObj *);
extern unsigned FUN_8001f9e0(void);
extern int FUN_800202b4(TObj *);
extern short FUN_8005e420(int, int);
extern void freeObjectLayer2(TObj *);
extern void redBirdStep0(TObj *);
extern void redBirdStep1(TObj *);
extern void redBirdStep2(TObj *);
extern void redBirdStep3(TObj *);
extern void redBirdStep4(TObj *);
extern void redBirdStep1B(TObj *);
extern void redBirdStep1C(TObj *);
extern short probeCollisionAtDepthB(TObj *, short, short);
extern void applyAnimVelocityXY(TObj *, unsigned short);
extern void applyAnimVelocityX(TObj *, unsigned short);
extern void FUN_8005f290(short *, int, int, int);
extern void unpackSpriteFrame(int, int, char *, int);
extern void loadTIM(char *, int, int, int, int);

/* Unpacks a frame of the bird and uploads it to VRAM. */
static __inline__ void draw(int a, int b)
{
    short r[4];
    r[0] = b * 0x20 + 0x1c0;
    r[1] = 0xa0;
    r[2] = 0x20;
    r[3] = 0x60;
    FUN_8005f290(r, 0, 0, 0);
    unpackSpriteFrame(DAT_1f800350, (short)a, SPRITE_UNPACK_BUFFER, 0xa001c0);
    loadTIM(SPRITE_UNPACK_BUFFER, (short)(b * 0x20 + 0x1c1), 0xa0, 0xe0, 0x1f0);
}

/* Handler of the red bird, which rests, attacks the player and can be bitten. */
void updateRedBird(TObj *o)
{
    int d;

    switch (o->b04) {
    case 0:
        o->box0 = 0x14;
        o->box1 = 0x28;
        o->box2 = 10;
        o->box3 = 0x1e;
        o->active = 1;
        o->w1e = 7;
        o->b0d = 1;
        o->w08 = FUN_8005e420(0xe0, 0x1f0);
        o->b0a = 6;
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        o->wac = 2;
        o->anim = PTR_8013ad38[0];
        FUN_8001fe6c(o);
        o->d3c = DAT_1f8002dc;
        o->movetab = MOVE_TABLE_0;
        o->timer = 1;
        *(signed char *)&o->b0f = -9;
        EX(o)->c4 = 0xffff;
        o->b04++;
        o->b6a = 0;
        o->step = 0;
        o->state = 0;
        o->substep = 0;
        o->wb4 = 0;
        EX(o)->c6 = 0;
        EX(o)->ca = 0;
        *(short *)&o->bbe = o->h->p.whole;
        EX(o)->c0 = o->y.p.whole;
        EX(o)->c2 = o->d->p.whole;
        o->d64 = 0x1000;
        break;
    case 1:
        if (DAT_8009c942 != 0) {
            FUN_800202b4(o);
            break;
        }
        if (o->b9e == 0) {
            switch (o->step) {
            case 0:
                switch (o->state) {
                case 0:
                    redBirdStep0(o);
                    break;
                case 1:
                    redBirdStep1(o);
                    break;
                case 2:
                    redBirdStep2(o);
                    break;
                case 3:
                    redBirdStep3(o);
                    break;
                case 4:
                    redBirdStep4(o);
                    break;
                }
                break;
            case 1:
                redBirdStep1B(o);
                break;
            }
        } else if (o->b9f == 0) {
            short t = o->h->p.whole;
            o->b9f = 0xf;
            EX(o)->d2 = t;
        } else {
            { int r = FUN_8001f9e0(); o->h->p.whole = (short)(EX(o)->d2 - 2) + (r & 3); }
            if (--o->b9f == 0) {
                o->b9e = 0;
                o->h->p.whole = EX(o)->d2;
            }
        }
        if (FUN_800202b4(o))
            EX(o)->ca = 1;
        else
            EX(o)->ca = 0;
        if (PLAYER_D->p.whole >= o->d->p.whole)
            o->w08 = FUN_8005e420(0xe0, 0x1f0);
        else
            o->w08 = FUN_8005e420(0xe0, 0x1f1);
        break;
    case 2:
        if (DAT_8009c942 != 0) {
            FUN_800202b4(o);
            break;
        }
        switch (o->step) {
        case 0:
            switch (o->state) {
            case 0:
                o->timer = 0x78;
                o->w22 = 1;
                o->wac = 3;
                o->anim = PTR_8013ad3c[0];
                FUN_8001fe6c(o);
                o->movetab = DAT_80077d90;
                o->state++;
                break;
            case 1:
                if (--o->timer == 0) {
                    o->wac = 2;
                    o->anim = PTR_8013ad38[0];
                    FUN_8001fe6c(o);
                    o->state++;
                }
                d = 32;
                if (o->animFrame)
                    d = -32;
                if (probeCollisionAtDepthB(o, o->h->p.whole + d, o->y.p.whole + 0x18) == 0) {
                    applyAnimVelocityXY(o, 0);
                    o->w22++;
                }
                break;
            case 2:
                if (*(unsigned short *)&o->wb4 != 0) {
                    if (--o->w22 == 0) {
                        o->active = 1;
                        o->b04 = 1;
                        o->step = 0;
                        o->state = 3;
                        o->substep = 0;
                    }
                    applyAnimVelocityXY(o, 1);
                } else {
                    if (--o->w22 == 0) {
                        o->active = 1;
                        o->b04 = 1;
                        o->step = 0;
                        o->state = 0;
                        o->substep = 0;
                    }
                }
                break;
            }
            if (FUN_800202b4(o)) {
                FUN_8001fec0(o);
                EX(o)->ca = 1;
            } else
                EX(o)->ca = 0;
            break;
        case 1:
            redBirdStep1C(o);
            if (FUN_800202b4(o)) {
                FUN_8001fec0(o);
                EX(o)->ca = 1;
            } else
                EX(o)->ca = 0;
            break;
        case 2:
            switch (o->state) {
            case 0:
                o->b0b = 1;
                o->b0f = 4;
                o->velV = -0x400;
                o->movetab = MOVE_TABLE_0;
                o->wac = 5;
                o->state++;
                o->anim = PTR_8013ad44[0];
                FUN_8001fe6c(o);
                break;
            case 1:
                applyAnimVelocityX(o, 1 - o->animFrame);
                if ((o->velV += 0x40) > 0x400)
                    o->velV = 0x400;
                o->y.raw += o->velV << 8;
                break;
            }
            if (o->animFrame & 1)
                o->d8c = (o->d8c + 0x14) & 0xff;
            else
                o->d8c = (o->d8c - 0x14) & 0xff;
            if (FUN_800202b4(o) == 0)
                o->b04 = 3;
            FUN_8001fec0(o);
            break;
        }
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
    if (EX(o)->ca == 1 && EX(o)->c4 != *(unsigned short *)o->anim) {
        EX(o)->c4 = *(unsigned short *)o->anim;
        EX(o)->c6 ^= 1;
        draw(EX(o)->c4, EX(o)->c6);
    }
}
#else
#include "TOBJ.H"
typedef struct { TObj o; unsigned short c0, c2, c4, c6, c8, ca, cc, ce, d0; short d2; } E;
#define EX(o) ((E *)(o))
extern unsigned char DAT_8009c942;
extern Fix16 *PLAYER_D;
extern int DAT_1f8002dc;
extern int DAT_1f800350;
extern char SPRITE_UNPACK_BUFFER[];
extern char MOVE_TABLE_0[];
extern char DAT_80077d90[];
extern void *PTR_8013ad38[];
extern void *PTR_8013ad3c[];
extern void *PTR_8013ad44[];
extern void FUN_8001fe6c(TObj *);
extern void FUN_8001fec0(TObj *);
extern unsigned FUN_8001f9e0(void);
extern int FUN_800202b4(TObj *);
extern short FUN_8005e420(int, int);
extern void freeObjectLayer2(TObj *);
extern void redBirdStep0(TObj *);
extern void redBirdStep1(TObj *);
extern void redBirdStep2(TObj *);
extern void redBirdStep3(TObj *);
extern void redBirdStep4(TObj *);
extern void redBirdStep1B(TObj *);
extern void redBirdStep1C(TObj *);
extern short probeCollisionAtDepthB(TObj *, short, short);
extern void applyAnimVelocityXY(TObj *, unsigned short);
extern void applyAnimVelocityX(TObj *, unsigned short);
extern void FUN_8005f290(short *, int, int, int);
extern void unpackSpriteFrame(int, int, char *, int);
extern void loadTIM(char *, int, int, int, int);

/* Unpacks a frame of the bird and uploads it to VRAM. */
static __inline__ void draw(int a, int b)
{
    short r[4];
    r[0] = b * 0x20 + 0x1c0;
    r[1] = 0xa0;
    r[2] = 0x20;
    r[3] = 0x60;
    FUN_8005f290(r, 0, 0, 0);
    unpackSpriteFrame(DAT_1f800350, (short)a, SPRITE_UNPACK_BUFFER, 0xa001c0);
    loadTIM(SPRITE_UNPACK_BUFFER, (short)(b * 0x20 + 0x1c1), 0xa0, 0xe0, 0x1f0);
}

/* Handler of the red bird, which rests, attacks the player and can be bitten. */
void updateRedBird(TObj *o)
{
    int d;

    switch (o->b04) {
    case 0:
        o->box0 = 0x14;
        o->box1 = 0x28;
        o->box2 = 10;
        o->box3 = 0x1e;
        o->active = 1;
        o->w1e = 7;
        o->b0d = 1;
        o->w08 = FUN_8005e420(0xe0, 0x1f0);
        o->b0a = 6;
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        o->wac = 2;
        o->anim = PTR_8013ad38[0];
        FUN_8001fe6c(o);
        o->d3c = DAT_1f8002dc;
        o->movetab = MOVE_TABLE_0;
        o->timer = 1;
        *(signed char *)&o->b0f = -9;
        EX(o)->c4 = 0xffff;
        o->b04++;
        o->b6a = 0;
        o->step = 0;
        o->state = 0;
        o->substep = 0;
        o->wb4 = 0;
        EX(o)->c6 = 0;
        EX(o)->ca = 0;
        *(short *)&o->bbe = o->h->p.whole;
        EX(o)->c0 = o->y.p.whole;
        EX(o)->c2 = o->d->p.whole;
        o->d64 = 0x1000;
        break;
    case 1:
        if (DAT_8009c942 != 0) {
            FUN_800202b4(o);
            break;
        }
        if (o->b9e == 0) {
            switch (o->step) {
            case 0:
                switch (o->state) {
                case 0:
                    redBirdStep0(o);
                    break;
                case 1:
                    redBirdStep1(o);
                    break;
                case 2:
                    redBirdStep2(o);
                    break;
                case 3:
                    redBirdStep3(o);
                    break;
                case 4:
                    redBirdStep4(o);
                    break;
                }
                break;
            case 1:
                redBirdStep1B(o);
                break;
            }
        } else if (o->b9f == 0) {
            short t = o->h->p.whole;
            o->b9f = 0xf;
            EX(o)->d2 = t;
        } else {
            { int r = FUN_8001f9e0(); o->h->p.whole = (short)(EX(o)->d2 - 2) + (r & 3); }
            if (--o->b9f == 0) {
                o->b9e = 0;
                o->h->p.whole = EX(o)->d2;
            }
        }
        if (FUN_800202b4(o))
            EX(o)->ca = 1;
        else
            EX(o)->ca = 0;
        if (PLAYER_D->p.whole >= o->d->p.whole)
            o->w08 = FUN_8005e420(0xe0, 0x1f0);
        else
            o->w08 = FUN_8005e420(0xe0, 0x1f1);
        break;
    case 2:
        if (DAT_8009c942 != 0) {
            FUN_800202b4(o);
            break;
        }
        switch (o->step) {
        case 0:
            switch (o->state) {
            case 0:
                o->timer = 0x78;
                o->w22 = 1;
                o->wac = 3;
                o->anim = PTR_8013ad3c[0];
                FUN_8001fe6c(o);
                o->movetab = DAT_80077d90;
                o->state++;
                break;
            case 1:
                if (--o->timer == 0) {
                    o->wac = 2;
                    o->anim = PTR_8013ad38[0];
                    FUN_8001fe6c(o);
                    o->state++;
                }
                d = 8;
                if (o->animFrame)
                    d = -8;
                if (probeCollisionAtDepthB(o, o->h->p.whole + d, o->y.p.whole + 0x18) == 0) {
                    applyAnimVelocityXY(o, 0);
                    o->w22++;
                }
                break;
            case 2:
                if (*(unsigned short *)&o->wb4 != 0) {
                    if (--o->w22 == 0) {
                        o->active = 1;
                        o->b04 = 1;
                        o->step = 0;
                        o->state = 3;
                        o->substep = 0;
                    }
                    applyAnimVelocityXY(o, 1);
                } else {
                    if (--o->w22 == 0) {
                        o->active = 1;
                        o->b04 = 1;
                        o->step = 0;
                        o->state = 0;
                        o->substep = 0;
                    }
                }
                break;
            }
            if (FUN_800202b4(o)) {
                FUN_8001fec0(o);
                EX(o)->ca = 1;
            } else
                EX(o)->ca = 0;
            break;
        case 1:
            redBirdStep1C(o);
            if (FUN_800202b4(o)) {
                FUN_8001fec0(o);
                EX(o)->ca = 1;
            } else
                EX(o)->ca = 0;
            break;
        case 2:
            switch (o->state) {
            case 0:
                o->b0b = 1;
                o->b0f = 4;
                o->velV = -0x400;
                o->movetab = MOVE_TABLE_0;
                o->wac = 5;
                o->state++;
                o->anim = PTR_8013ad44[0];
                FUN_8001fe6c(o);
                break;
            case 1:
                applyAnimVelocityX(o, 1 - o->animFrame);
                if ((o->velV += 0x40) > 0x400)
                    o->velV = 0x400;
                o->y.raw += o->velV << 8;
                break;
            }
            if (o->animFrame & 1)
                o->d8c = (o->d8c + 0x14) & 0xff;
            else
                o->d8c = (o->d8c - 0x14) & 0xff;
            if (FUN_800202b4(o) == 0)
                o->b04 = 3;
            FUN_8001fec0(o);
            break;
        }
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
    if (EX(o)->ca == 1 && EX(o)->c4 != *(unsigned short *)o->anim) {
        EX(o)->c4 = *(unsigned short *)o->anim;
        EX(o)->c6 ^= 1;
        draw(EX(o)->c4, EX(o)->c6);
    }
}
#endif
