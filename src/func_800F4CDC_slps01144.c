// JP-only (x00), written from the disassembly
// VERSION SLPS_01144 x00 800F4CDC 5464
// FLAGS -O2 -G0 -fno-strength-reduce
#if defined(VERSION_SLPS_01144)
#include "gv2.h"
#include "TOBJ.H"
#include "raw7.h"
typedef struct { unsigned char b0; unsigned char b1; short w2; char p4[8]; short wc; short we; char p10[0x28 - 0x10]; unsigned short w28, w2a; } PL;

extern TObj *D_8009DEE0;
extern TObj *D_800A0C7C;
extern volatile unsigned short D_8009F200[];
extern unsigned short JOYPAD_STATE, BUTTON_MASK_B;
extern unsigned char D_80114514[][2];
extern unsigned char D_80114674[];
extern char D_800111F4[];
extern void func_800EFD70(TObj *);
extern void func_80020E0C(TObj *, int);
extern void func_80020E38(TObj *);
extern void func_8001E458(int, int);
extern void startPadVibration(int, int, int, int);
extern void func_8001E388(int, int);
extern void playerSpinPlaceAndAccelerate(TObj *, int, short);
extern void func_80109C5C(TObj *);
extern void func_8010A00C(TObj *);

/* Sets an animation of the object. */
static __inline__ void setanim(TObj *o, unsigned short anim)
{
    TObj *p = D_8009DEE0;
    p->animTimer = anim;
    if (p->animFrame != anim) {
        p->animTimer = anim;
        func_800EFD70(o);
        func_80020E0C(o, 0);
        D_8009DEE0->animFrame = D_8009DEE0->animTimer;
    }
}

/* Turns the player around the object they hold. */
static __inline__ void rot(TObj *o)
{
    PL *p = (PL *)D_8009DEE0;
    o->wb6 += p->we;
    if ((unsigned short)o->wb6 < 0x800) U8(p, 8) = 1;
    if ((unsigned)((unsigned short)o->wb6 - 0x800) < 0x800) (*(unsigned char*)&D_8009DEE0->w08) = 0;
    if ((unsigned short)(o->wb6 + 0x7ff) < 0x800) (*(unsigned char*)&D_8009DEE0->w08) = 0;
    if ((unsigned short)(o->wb6 + 0xfff) < 0x800) (*(unsigned char*)&D_8009DEE0->w08) = 1;
}

#define SETTBL(o) \
    { \
        unsigned char *b = D_80114514[o->wb2]; \
        PL *q = (PL *)D_8009DEE0; \
        q->we = b[0]; \
        q->w2 = b[1]; \
    }

#define SND(k) \
    func_8001E388(3, k); \
    D_8009DEE0->b0a = D_800A0C7C->b0c;

#define SNDB(k) \
    D_8009DEE0->b0a = D_800A0C7C->b0c; \
    func_8001E388(3, k);

#define INC1(o, n) \
    { \
        int w = o->wb2; \
        int x; \
        if (w >= n) x = w; \
        else x = w + 1; \
        o->wb2 = x; \
    }
#define INC2(o, n) \
    { \
        int w = o->wb2; \
        short x; \
        if (w < n) x = w + 1; \
        else x = w; \
        o->wb2 = x; \
    }
#define DEC(o) \
    { \
        int w = o->wb2; \
        if (w > 0) w--; \
        o->wb2 = w; \
    }

#define QBLK(o) \
    { \
        TObj *q = D_800A0C7C; \
        switch (q->type) { \
        case 14: \
            { int t = (o->animFrame & 1) * 6 + 4; o->d30 = q->d30 + t; } \
            o->d34 = q->d34 + 6; \
            break; \
        case 66: \
            o->d30 = q->h->p.whole; \
            o->d34 = q->y.p.whole; \
            break; \
        } \
    }

/* Places the player who spins and changes their animation as they turn. */
static __inline__ void swing(TObj *o, short i, short a)
{
    playerSpinPlaceAndAccelerate(o, i, a);
    o->anim = D_800111F4;
    if (o->animFrame & 1) {
        func_80020E0C(o, D_80114674[i]);
        o->d8c = 0x100 - (i << 2);
    } else {
        func_80020E0C(o, D_80114674[i]);
        o->d8c = i << 2;
    }
}

/* Step 5 of the player: spins around the object they hold, faster with each push. */
void func_800F4CDC_slps01144(TObj *o)
{
    PL *p;
    short a;
    short i;
    short f;

    D_8009DEE0->b0a = 0xff;
    switch (o->state) {
    case 0:
        o->wb6 = 0;
        {
            signed char c = (*(signed char*)&D_8009DEE0->step);
            (*(unsigned char*)&o->wac) = 2;
            o->wb2 = c + 1;
        }
        D_8009DEE0->step = 0;
        (*(unsigned char*)&D_8009DEE0->w08) = 0;
        (*(unsigned char*)((char*)&D_8009DEE0->w08 + 1)) = 0;
        D_8009DEE0->b0a = D_800A0C7C->b0c;
        {
            PL *q = (PL *)D_8009DEE0;
            q->wc = 0;
            q->w2 = 0;
            q->we = 0;
            q->w28 = 0xffff;
            q->w2a = 0xffff;
        }
        o->velH = 0;
        o->velV = 0;
        o->wb0 = 0;
        o->ba4 = 0;
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        func_8001E458(4, 0x7f);
        SETTBL(o);
        o->state = 1;
    case 1:
        rot(o);
        if (o->wb6 == 0) {
            if (o->animFrame & 1) {
                if (((PL *)D_8009DEE0)->we > 0) {
                    D_8009DEE0->b0a = D_800A0C7C->b0c;
                    if (D_8009F200[0] & 0x8000) INC1(o, 9);
                    if (D_8009F200[0] & 0x2000) {
                        o->animFrame = 0;
                        D_800A0C7C->state = 0;
                    }
                    SETTBL(o);
                }
            } else {
                if (((PL *)D_8009DEE0)->we > 0) {
                    D_8009DEE0->b0a = D_800A0C7C->b0c;
                    if (D_8009F200[0] & 0x2000) INC1(o, 9);
                    if (D_8009F200[0] & 0x8000) {
                        o->animFrame = 1;
                        D_800A0C7C->state = 0;
                    }
                    SETTBL(o);
                }
            }
        }
        setanim(o, 6);
        func_80020E38(o);
        D_8009DEE0->visible = 0x20;
        a = (short)o->wb6 >> 4;
        i = ((unsigned short)((short)o->wb6 >> 4) >> 2) & 0x3f;
        QBLK(o);
        playerSpinPlaceAndAccelerate(o, i, a);
        if (JOYPAD_STATE & BUTTON_MASK_B) {
            o->b9c = 1;
            (*(unsigned char*)&o->wac) = 0;
            func_80109C5C(o);
            o->h->p.whole += (o->animFrame & 1) ? 16 : -16;
            (*(signed char*)&o->b0f) = -8;
            o->wb0 = 0;
            D_8009DEE0->visible = 0;
            o->timer = 6;
            o->d30 = 0;
            o->d34 = 0;
            o->velX = 0;
            o->velY = 0;
            o->wb0 = 0;
            o->b9e = 0;
            o->step = 9;
            o->state = 0;
            break;
        }
        if (o->wb2 >= 2) o->state = 2;
        break;
    case 2:
        rot(o);
        if (o->wb6 == 0) {
            if (o->animFrame & 1) {
                if (((PL *)D_8009DEE0)->we > 0) {
                    SND(0);
                    if (D_8009F200[0] & 0x8000) INC2(o, 9);
                    if (D_8009F200[0] & 0x2000) DEC(o);
                    SETTBL(o);
                } else {
                    SNDB(0);
                    if (D_8009F200[0] & 0x8000) INC2(o, 3);
                    if (D_8009F200[0] & 0x2000) DEC(o);
                    SETTBL(o);
                    ((PL *)D_8009DEE0)->we = -((PL *)D_8009DEE0)->we;
                }
            } else {
                if (((PL *)D_8009DEE0)->we > 0) {
                    SND(0);
                    if (D_8009F200[0] & 0x2000) INC1(o, 9);
                    if (D_8009F200[0] & 0x8000) DEC(o);
                    SETTBL(o);
                } else {
                    SNDB(0);
                    if (D_8009F200[0] & 0x2000) INC1(o, 3);
                    if (D_8009F200[0] & 0x8000) DEC(o);
                    SETTBL(o);
                    ((PL *)D_8009DEE0)->we = -((PL *)D_8009DEE0)->we;
                }
            }
        }
        a = (short)o->wb6 >> 4;
        i = ((unsigned short)((short)o->wb6 >> 4) >> 2) & 0x3f;
        D_8009DEE0->animFrame = 0xffff;
        o->anim = D_800111F4;
        func_80020E0C(o, D_80114674[i]);
        D_8009DEE0->visible = 0x20;
        QBLK(o);
        playerSpinPlaceAndAccelerate(o, i, a);
        if (JOYPAD_STATE & BUTTON_MASK_B) {
            func_8010A00C(o);
            if (o->wb6 > o->d88) (*(unsigned char*)((char*)&D_8009DEE0->w08 + 1)) = 1;
            else (*(unsigned char*)((char*)&D_8009DEE0->w08 + 1)) = 0;
            o->state = 3;
            break;
        }
        if (o->wb2 >= 4) o->state = 4;
        if (o->wb2 < 2) o->state = 1;
        break;
    case 3:
        rot(o);
        if (o->wb6 == 0) {
            if (o->animFrame & 1) {
                if (((PL *)D_8009DEE0)->we > 0) {
                    SNDB(2);
                    (*(unsigned char*)((char*)&D_8009DEE0->w08 + 1)) = 0;
                    SETTBL(o);
                } else {
                    SNDB(2);
                }
            } else {
                if (((PL *)D_8009DEE0)->we > 0) {
                    SNDB(2);
                    (*(unsigned char*)((char*)&D_8009DEE0->w08 + 1)) = 0;
                    SETTBL(o);
                } else {
                    SNDB(2);
                }
            }
        }
        a = (short)o->wb6 >> 4;
        i = ((unsigned short)((short)o->wb6 >> 4) >> 2) & 0x3f;
        D_8009DEE0->animFrame = 0xffff;
        o->anim = D_800111F4;
        func_80020E0C(o, D_80114674[i]);
        QBLK(o);
        playerSpinPlaceAndAccelerate(o, i, a);
        if ((*(unsigned char*)((char*)&D_8009DEE0->w08 + 1)) != 0) break;
        if (o->wb6 > o->d88) {
            (*(unsigned char*)&o->wac) = 0;
            (*(signed char*)&o->b0f) = -8;
            o->wb0 = 0;
            D_8009DEE0->visible = 0;
            o->timer = 6;
            o->b9e = 4;
            o->d30 = 0;
            o->d34 = 0;
            o->velX = 0;
            o->velY = 0;
            o->wb0 = 0;
            o->step = 9;
            o->state = 0;
        }
        break;
    case 4:
        {
            TObj *q = D_8009DEE0;
            U8(q, 9) = 0;
            q->animFrame = 0xffff;
            D_8009DEE0->b0a = 0;
        }
        f = 0;
        rot(o);
        if (o->wb6 < -0xffe) {
            SETTBL(o);
            f = 1;
        }
        if (o->wb6 > 0xffe) {
            SETTBL(o);
            f = 1;
        }
        if (f) {
            o->wb6 = 0;
            if (o->animFrame & 1) {
                SND(2);
                if (D_8009F200[0] & 0x8000) INC2(o, 9);
                if (D_8009F200[0] & 0x2000) DEC(o);
            } else {
                SND(2);
                if (D_8009F200[0] & 0x2000) INC1(o, 9);
                if (D_8009F200[0] & 0x8000) DEC(o);
            }
            if ((JOYPAD_STATE & BUTTON_MASK_B) && o->wb2 < 4) o->wb2 = 4;
            SETTBL(o);
        }
        a = (short)o->wb6 >> 4;
        i = ((unsigned short)((short)o->wb6 >> 4) >> 2) & 0x3f;
        QBLK(o);
        swing(o, i, a);
        if (JOYPAD_STATE & BUTTON_MASK_B) {
            func_80109C5C(o);
            if (o->wb6 > o->d88) (*(unsigned char*)((char*)&D_8009DEE0->w08 + 1)) = 1;
            else (*(unsigned char*)((char*)&D_8009DEE0->w08 + 1)) = 0;
            o->state = 5;
            break;
        }
        if (o->wb2 < 4) o->state = 2;
        break;
    case 5:
        p = (PL *)D_8009DEE0;
        ((TObj *)p)->animFrame = 0xffff;
        f = 0;
        rot(o);
        if (o->wb6 < -0xfff) {
            SETTBL(o);
            f = 1;
        }
        if (o->wb6 > 0xfff) {
            SETTBL(o);
            f = 1;
        }
        if (f) {
            o->wb6 = 0;
            if (((PL *)D_8009DEE0)->we > 0) {
                SNDB(2);
                (*(unsigned char*)((char*)&D_8009DEE0->w08 + 1)) = 0;
                SETTBL(o);
            } else {
                SNDB(2);
            }
        }
        a = (short)o->wb6 >> 4;
        i = ((unsigned short)((short)o->wb6 >> 4) >> 2) & 0x3f;
        QBLK(o);
        swing(o, i, a);
        if ((*(unsigned char*)((char*)&D_8009DEE0->w08 + 1)) != 0) break;
        if (o->wb6 > o->d88) {
            o->wb6 = o->d88;
            playerSpinPlaceAndAccelerate(o, i, o->wb6 >> 4);
            {
                PL *q = (PL *)D_8009DEE0;
                U8(q, 8) = 0;
                q->we = 0;
                ((PL *)D_8009DEE0)->w2 = 0;
            }
            (*(unsigned char*)&o->wac) = 0;
            (*(signed char*)&o->b0f) = -8;
            o->wb0 = 0;
            D_8009DEE0->visible = 0;
            o->timer = 6;
            o->b9e = 4;
            o->d30 = 0;
            o->d34 = 0;
            o->velX = 0;
            o->velY = 0;
            o->wb0 = 0;
            o->step = 9;
            o->state = 0;
        }
        break;
    }
}
#endif
