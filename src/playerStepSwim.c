// FUNC 8010d390 1120 X000
// MATCHING 8010d390 1120
// VERSION SLPS_01144 x00 8010CCF4 1348
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"
#include "raw7.h"
typedef struct {
    char pad0[8];
    unsigned char b8;
    char pad9[0x2c - 9];
    unsigned short w2c;
    unsigned short w2e;
} G330;
extern G330 *PLAYER_EXT;
extern unsigned char DAT_8009ce3d;
extern unsigned char DAT_8009cffb;
extern unsigned short GAME, GAME_SELECTED_SECTION;
extern unsigned short PAD_PRESSED;
extern unsigned short JOYPAD_STATE, BUTTON_MASK_A, BUTTON_MASK_B;
extern void playerSwimDirFromPadB(TObj *);
extern void playerReleaseBittenAndClearFlags(TObj *);
extern void PlayerSetAnimIfChanged(TObj *, int);
extern int AnimAdvance(TObj *);
extern short GVARS_PLAYER_DRIFT_H, GVARS_PLAYER_DRIFT_Y;
extern short f1(int, int), f2(int, int);
extern void f3(TObj *), f4(TObj *, int, int), f5(TObj *, int, int, int);

/* Moves the player who swims, with the current of the water. */
static __inline__ void swimMove(TObj *o)
{
    if (o->wb2 > 0x400) o->wb2 = 0x400;
    if (o->wb2 < 0) o->wb2 = 0;
    o->h->raw += GVARS_PLAYER_DRIFT_H * 0x100;
    o->y.raw += GVARS_PLAYER_DRIFT_Y * 0x100;
    o->velH = f1(o->wb6, o->wb2);
    o->velV = f2(o->wb6, o->wb2);
    o->h->raw += o->velH * 0x100;
    o->y.raw += o->velV * 0x100;
    f3(o);
    f4(o, o->h->p.whole, (short)(o->y.p.whole + 0x10));
    f5(o, o->h->p.whole, o->y.p.whole, (short)o->animFrame);
}
extern void playerSetAnim(TObj *, int, int);

/* Step 0x3D of the player: swims on the surface. */
void func_8010CCF4(TObj *o)
{
    unsigned int d;
    unsigned short dd;
    short flag;
    short w;
    unsigned short h;

    playerSwimDirFromPadB(o);
    switch (o->state) {
    case 0:
        o->b9e = 0;
        (*(unsigned char*)&o->waa) = 0;
        o->ba7 = 0;
        U8(o, 0xc3) = 0;
        o->d8c = 0;
        o->wb0 = 0;
        PLAYER_EXT->b8 = 0;
        U8(o, 0xca) = 1;
        o->timer = 10;
        playerReleaseBittenAndClearFlags(o);
        o->ba4 = 0;
        o->b69 = 0;
        if (o->animFrame & 1) {
            o->w76 = 4;
            o->wb6 = 0x80;
        } else {
            o->w76 = 0;
            o->wb6 = 0;
        }
        o->wb2 = 0;
        PlayerSetAnimIfChanged(o, 0x43);
        o->state++;
    case 1:
        break;
    default:
        return;
    }
    if (AnimAdvance(o)) {
        PLAYER_EXT->w2c = 0x47;
        if (PLAYER_EXT->w2e != 0x47)
            PlayerSetAnimIfChanged(o, 0x47);
    }
    switch (o->w76 & 7) {
    case 0: o->w7a = 0; break;
    case 1: o->w7a = 0x20; break;
    case 2: o->w7a = 0x40; break;
    case 3: o->w7a = 0x60; break;
    case 4: o->w7a = 0x80; break;
    case 5: o->w7a = 0xa0; break;
    case 6: o->w7a = 0xc0; break;
    case 7: o->w7a = 0xe0; break;
    }
    if (o->w76 & 8)
        o->w74 = 0;
    else
        o->w74 = 0x200;
    d = ((unsigned short)o->w7a - (unsigned short)o->wb6) & 0xff;
    dd = d;
    if (d) {
        if (dd < 0x80)
            o->wb6 += 4;
        else
            o->wb6 -= 4;
    }
    o->wb6 = (unsigned char)o->wb6;
    if (((o->wb6 - 0x40) & 0xff) < 0x80) {
        o->animFrame = 1;
        o->d8c = (o->wb6 + 0x80) & 0xff;
    } else {
        o->animFrame = 0;
        o->d8c = o->wb6;
    }
    if ((short)(o->w74 - o->wb2) > 0)
        o->wb2 += 8;
    else
        o->wb2 -= 8;
    if (JOYPAD_STATE & BUTTON_MASK_A) {
        PLAYER_EXT->w2c = 0x43;
        if (PLAYER_EXT->w2e != 0x43) {
            PlayerSetAnimIfChanged(o, 0x43);
            o->wb2 = 0x400;
        }
    }
    swimMove(o);
    if (o->y.p.whole < o->w56)
        o->y.p.whole = o->w56;
    w = o->w56;
    if (w + 0x10 < o->y.p.whole) {
        if (DAT_8009ce3d == 0xff || DAT_8009cffb) {
            flag = 0;
            if (GAME == 10 && (GAME_SELECTED_SECTION == 1 || GAME_SELECTED_SECTION == 5)) {
                o->y.p.whole = w + 0x10;
                flag = 1;
            }
            if (!flag) {
                playerSetAnim(o, 0x44, 0);
                o->step = 0x3e;
                o->state = 0;
            }
        } else {
            o->y.p.whole = w + 0x10;
        }
    }
    if (JOYPAD_STATE & BUTTON_MASK_B) {
        U8(o, 0xca) = 0;
        flag = 0;
        if ((*(volatile unsigned short *)&PAD_PRESSED & 0x1000) && GAME == 10
            && (GAME_SELECTED_SECTION == 1 || GAME_SELECTED_SECTION == 5) && o->d->p.whole == 0 && o->y.p.whole < -0xe3) {
            h = o->h->p.whole;
            if ((unsigned short)(h - 0x1cd) < 0x20)
                flag = 1;
            if ((unsigned short)(h - 0x33f) < 0x20)
                flag++;
        }
        if (flag) {
            (*(unsigned char*)((char*)&o->da0 + 1)) = 0;
            o->step = 0x11;
        } else {
            playerSetAnim(o, 4, 0);
            PLAYER_EXT->w2e = 0xff;
            o->step = 0x43;
        }
        o->state = 0;
    }
}
#else
#include "TOBJ.H"
#include "raw7.h"
typedef struct {
    char pad0[8];
    unsigned char b8;
    char pad9[0x2c - 9];
    unsigned short w2c;
    unsigned short w2e;
} G330;
extern G330 *PLAYER_EXT;
extern unsigned char DAT_8009ce3d;
extern unsigned char DAT_8009cffb;
extern unsigned short GAME, GAME_SELECTED_SECTION;
extern unsigned short PAD_PRESSED;
extern unsigned short JOYPAD_STATE, BUTTON_MASK_A, BUTTON_MASK_B;
extern void playerSwimDirFromPadB(TObj *);
extern void playerReleaseBittenAndClearFlags(TObj *);
extern void PlayerSetAnimIfChanged(TObj *, int);
extern int AnimAdvance(TObj *);
extern void playerSwimMove(TObj *);
extern void playerSetAnim(TObj *, int, int);

/* Step 0x3D of the player: swims on the surface. */
void playerStepSwim(TObj *o)
{
    unsigned int d;
    unsigned short dd;
    short flag;
    short w;
    unsigned short h;

    playerSwimDirFromPadB(o);
    switch (o->state) {
    case 0:
        o->b9e = 0;
        (*(unsigned char*)&o->waa) = 0;
        o->ba7 = 0;
        U8(o, 0xc3) = 0;
        o->d8c = 0;
        o->wb0 = 0;
        PLAYER_EXT->b8 = 0;
        U8(o, 0xca) = 1;
        o->timer = 10;
        playerReleaseBittenAndClearFlags(o);
        o->ba4 = 0;
        o->b69 = 0;
        if (o->animFrame & 1) {
            o->w76 = 4;
            o->wb6 = 0x80;
        } else {
            o->w76 = 0;
            o->wb6 = 0;
        }
        o->wb2 = 0;
        PlayerSetAnimIfChanged(o, 0x43);
        o->state++;
    case 1:
        break;
    default:
        return;
    }
    if (AnimAdvance(o)) {
        PLAYER_EXT->w2c = 0x47;
        if (PLAYER_EXT->w2e != 0x47)
            PlayerSetAnimIfChanged(o, 0x47);
    }
    switch (o->w76 & 7) {
    case 0: o->w7a = 0; break;
    case 1: o->w7a = 0x20; break;
    case 2: o->w7a = 0x40; break;
    case 3: o->w7a = 0x60; break;
    case 4: o->w7a = 0x80; break;
    case 5: o->w7a = 0xa0; break;
    case 6: o->w7a = 0xc0; break;
    case 7: o->w7a = 0xe0; break;
    }
    if (o->w76 & 8)
        o->w74 = 0;
    else
        o->w74 = 0x200;
    d = ((unsigned short)o->w7a - (unsigned short)o->wb6) & 0xff;
    dd = d;
    if (d) {
        if (dd < 0x80)
            o->wb6 += 4;
        else
            o->wb6 -= 4;
    }
    o->wb6 = (unsigned char)o->wb6;
    if (((o->wb6 - 0x40) & 0xff) < 0x80) {
        o->animFrame = 1;
        o->d8c = (o->wb6 + 0x80) & 0xff;
    } else {
        o->animFrame = 0;
        o->d8c = o->wb6;
    }
    if ((short)(o->w74 - o->wb2) > 0)
        o->wb2 += 8;
    else
        o->wb2 -= 8;
    if (JOYPAD_STATE & BUTTON_MASK_A) {
        PLAYER_EXT->w2c = 0x43;
        if (PLAYER_EXT->w2e != 0x43) {
            PlayerSetAnimIfChanged(o, 0x43);
            o->wb2 = 0x400;
        }
    }
    playerSwimMove(o);
    if (o->y.p.whole < o->w56)
        o->y.p.whole = o->w56;
    w = o->w56;
    if (w + 0x10 < o->y.p.whole) {
        if (DAT_8009ce3d == 0xff || DAT_8009cffb) {
            flag = 0;
            if (GAME == 10 && (GAME_SELECTED_SECTION == 1 || GAME_SELECTED_SECTION == 5)) {
                o->y.p.whole = w + 0x10;
                flag = 1;
            }
            if (!flag) {
                playerSetAnim(o, 0x44, 0);
                o->step = 0x3e;
                o->state = 0;
            }
        } else {
            o->y.p.whole = w + 0x10;
        }
    }
    if (JOYPAD_STATE & BUTTON_MASK_B) {
        U8(o, 0xca) = 0;
        flag = 0;
        if ((*(volatile unsigned short *)&PAD_PRESSED & 0x10) && GAME == 10
            && (GAME_SELECTED_SECTION == 1 || GAME_SELECTED_SECTION == 5) && o->d->p.whole == 0 && o->y.p.whole < -0xe3) {
            h = o->h->p.whole;
            if ((unsigned short)(h - 0x1cd) < 0x20)
                flag = 1;
            if ((unsigned short)(h - 0x33f) < 0x20)
                flag++;
        }
        if (flag) {
            (*(unsigned char*)((char*)&o->da0 + 1)) = 0;
            o->step = 0x11;
        } else {
            playerSetAnim(o, 4, 0);
            PLAYER_EXT->w2e = 0xff;
            o->step = 0x43;
        }
        o->state = 0;
    }
}
#endif
