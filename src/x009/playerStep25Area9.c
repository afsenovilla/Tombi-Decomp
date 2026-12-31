// FUNC 8011e688 1600 X009
// MATCHING 8011e688 1600
// VERSION SLPS_01144 x09 8011D7EC 1624
#if defined(VERSION_SLPS_01144)
#include "spad.h"
#include "gv2.h"
#include "TOBJ.H"
#include "raw7.h"
#include "gamestate.h"
extern TObj *PLAYER_EXT;
extern TObj *GRABBED_OBJECT;
extern unsigned char DAT_801152e8[];
extern volatile unsigned short PAD_PRESSED[];
extern void PlayerSetAnimIfChanged(TObj *, int);
extern void SfxPlay2(int, int);
extern void SfxPlay3(int, int);
extern short probeSidesAndApplyTileResponse(TObj *, int, int);
extern void playerSetFallLean(TObj *);
extern int columnProbeA(TObj *, short, short, int);
extern short tileCollideColumnAtX(TObj *, short, short, int);
extern short columnProbeB(TObj *, short, short, int);

typedef struct TQ { char p0[0x20]; short f20; char p1[0x2e - 0x22]; unsigned short f2e; char p2[0x84 - 0x30]; int f84; int f88; int f8c; } TQ;

/* Player step of area 9: climbs the side of a moving flower platform. */
void func_8011D7EC(TObj *o)
{
    TObj *p;
    short x, s;
    int v;
    short yy;
    unsigned short dx, dy;
    volatile unsigned short *k;

    o->h->p.whole += GRABBED_OBJECT->velX;
    o->y.p.whole += GRABBED_OBJECT->velY;
    switch (o->state) {
    case 0:
        PlayerSetAnimIfChanged(o, 10);
        o->d8c = 0;
        o->wb6 = 0;
        (*(unsigned short*)&PLAYER_EXT->type) = 0;
        o->wb2 = 0;
        o->velH = 0;
        o->velV = 0;
        (*(unsigned char*)&o->waa) = 1;
        o->state++;
    case 1:
        k = PAD_PRESSED;
        s = 0;
        if (!(*k & 0x5000)) {
            PlayerSetAnimIfChanged(o, 10);
        } else if (*k & 0x1000) {
            PlayerSetAnimIfChanged(o, 0xb);
            v = o->h->p.whole;
            if (o->animFrame & 1)
                x = v - 8;
            else
                x = v + 8;
            yy = o->y.p.whole;
            p = GRABBED_OBJECT;
            dx = x - (p->h->p.whole - p->box0);
            dy = p->y.p.whole + (p->box3 - p->box2);
            if ((unsigned short)dx < p->box1) {
                int c = -0x15;
                s += columnProbeA(o, dx, yy + c - dy, p->subtype);
            }
            p = GRABBED_OBJECT;
            dx = x - (p->h->p.whole - p->box0);
            dy = p->y.p.whole + (p->box3 - p->box2);
            if ((unsigned short)dx < p->box1) {
                int c = -0x15;
                s += columnProbeA(o, dx, o->y.p.whole + c - dy, p->subtype);
            }
            if (s == 0)
                o->y.raw += -0x18000;
            if ((SPAD.s1f8 & 0xf) == 0)
                SfxPlay2(0x1d, 0);
        } else if (*k & 0x4000) {
            PlayerSetAnimIfChanged(o, 0xc);
            if ((SPAD.s1f8 & 0xf) == 0)
                SfxPlay2(0x1d, 0);
            o->y.raw += 0x28000;
            if (o->b69) {
                o->d8c = DAT_801152e8[o->wb0];
                (*(unsigned char*)&o->waa) = 0;
                o->b9e = 0;
                o->step = 0;
                o->state = 0;
                break;
            }
            v = o->h->p.whole;
            if (o->animFrame & 1)
                x = v + 8;
            else
                x = v - 8;
            yy = o->y.p.whole + 0x10;
            p = GRABBED_OBJECT;
            dx = x - (p->h->p.whole - p->box0);
            dy = yy - (p->y.p.whole + (p->box3 - p->box2));
            if ((unsigned short)dx < p->box1) {
                if (o->b69 || tileCollideColumnAtX(o, dx, dy, p->subtype)) {
                    o->d8c = DAT_801152e8[o->wb0];
                    (*(unsigned char*)&o->waa) = 0;
                    o->b9e = 0;
                    o->step = 0;
                    o->state = 0;
                }
            }
        }
        {
            Fix16 *h = o->h;
            v = h->p.whole;
            if (o->animFrame & 1)
                h->p.whole = v - 2;
            else
                h->p.whole = v + 2;
        }
        v = o->h->p.whole;
        if (o->animFrame & 1)
            x = v - 8;
        else
            x = v + 8;
        yy = o->y.p.whole - 0x10;
        p = GRABBED_OBJECT;
        dx = x - (p->h->p.whole - p->box0);
        dy = yy - (p->y.p.whole + (p->box3 - p->box2));
        if ((unsigned short)dx < p->box1) {
            s = columnProbeB(o, dx, dy, p->subtype);
            switch (s) {
            case 0:
                v = 1; (*(unsigned char*)&PLAYER_EXT->w08) = v;
                {
                    Fix16 *h = o->h;
                    short n;
                    v = h->p.whole;
                    if (o->animFrame & 1)
                        n = v + 4;
                    else
                        n = v - 4;
                    h->p.whole = n;
                }
                o->velX = 0;
                o->velY = 0;
                o->wb2 = 0;
                o->velH = 0;
                o->velV = 0;
                (*(unsigned char*)&o->wac) = 1;
                {
                    int a = 16;
                    unsigned short fs = o->animFrame;
                    ((TQ *)o)->f84 = 0;
                    if (fs & 1)
                        a = 0xf0;
                    ((TQ *)o)->f20 = 10;
                    ((TQ *)o)->f88 = a;
                    ((TQ *)o)->f8c = 0;
                }
                o->step = 2;
                o->state = 3;
                (*(unsigned char*)&o->waa) = 0;
                break;
            case 2:
                o->b9e = 5;
                o->step = 0x26;
                o->state = 0;
                break;
            }
        }
        break;
    }
    if (SPAD.s1fc & SPAD.s3c6) {
        {
            Fix16 *h; int f;
        f = 1;
        o->b9c = f;
        o->b9e = 0;
        (*(unsigned char*)&o->waa) = 0;
            h = o->h;
            f = o->animFrame & 1;
            v = h->p.whole;
            if (f) h->p.whole = v + 0x10; else h->p.whole = v - 0x10;
        }
        if (GAME.area00_eventControl & 0x40) {
            if (PAD_PRESSED[0] & SPAD.s3c4)
                o->ba7 = 1;
        }
        o->step = 2;
        o->state = 0;
    }
    if (o->b69) {
        SfxPlay3(0x1c, 0x7f);
        (*(unsigned char*)&PLAYER_EXT->w08) = 0;
        o->ba7 = 0;
        (*(unsigned char*)&o->wac) = 0;
        o->b9c = 0;
        o->b9e = 0;
        (*(unsigned char*)&o->waa) = 0;
        o->d8c = DAT_801152e8[o->wb0];
        o->step = 3;
        o->state = 1;
    } else if (probeSidesAndApplyTileResponse(o, 0, 0)) {
        SfxPlay3(0x1c, 0x7f);
        (*(unsigned char*)&PLAYER_EXT->w08) = 0;
        o->ba7 = 0;
        (*(unsigned char*)&o->wac) = 0;
        o->b9c = 0;
        o->b9e = 0;
        (*(unsigned char*)&o->waa) = 0;
        o->d8c = DAT_801152e8[o->wb0];
        o->step = 0;
        o->state = 0;
    }
}
#else
#include "spad.h"
#include "gv2.h"
#include "TOBJ.H"
#include "raw7.h"
#include "gamestate.h"
extern TObj *PLAYER_EXT;
extern TObj *GRABBED_OBJECT;
extern unsigned char DAT_801152e8[];
extern volatile unsigned short PAD_PRESSED[];
extern void PlayerSetAnimIfChanged(TObj *, int);
extern void SfxPlay2(int, int);
extern void SfxPlay3(int, int);
extern short probeSidesAndApplyTileResponse(TObj *, int, int);
extern void playerSetFallLean(TObj *);
extern int columnProbeA(TObj *, short, short, int);
extern short tileCollideColumnAtX(TObj *, short, short, int);
extern short columnProbeB(TObj *, short, short, int);

/* Player step of area 9: climbs the side of a moving flower platform. */
void playerStep25Area9(TObj *o)
{
    TObj *p;
    short x, s;
    int v;
    short yy;
    unsigned short dx, dy;
    volatile unsigned short *k;

    o->h->p.whole += GRABBED_OBJECT->velX;
    o->y.p.whole += GRABBED_OBJECT->velY;
    switch (o->state) {
    case 0:
        PlayerSetAnimIfChanged(o, 10);
        o->d8c = 0;
        o->wb6 = 0;
        (*(unsigned short*)&PLAYER_EXT->type) = 0;
        o->wb2 = 0;
        o->velH = 0;
        o->velV = 0;
        (*(unsigned char*)&o->waa) = 1;
        o->state++;
    case 1:
        k = PAD_PRESSED;
        s = 0;
        if (!(*k & 0x50)) {
            PlayerSetAnimIfChanged(o, 10);
        } else if (*k & 0x10) {
            PlayerSetAnimIfChanged(o, 0xb);
            v = o->h->p.whole;
            if (o->animFrame & 1)
                x = v - 8;
            else
                x = v + 8;
            yy = o->y.p.whole;
            p = GRABBED_OBJECT;
            dx = x - (p->h->p.whole - p->box0);
            dy = p->y.p.whole + (p->box3 - p->box2);
            if ((unsigned short)dx < p->box1) {
                int c = -0x15;
                s += columnProbeA(o, dx, yy + c - dy, p->subtype);
            }
            p = GRABBED_OBJECT;
            dx = x - (p->h->p.whole - p->box0);
            dy = p->y.p.whole + (p->box3 - p->box2);
            if ((unsigned short)dx < p->box1) {
                int c = -0x15;
                s += columnProbeA(o, dx, o->y.p.whole + c - dy, p->subtype);
            }
            if (s == 0)
                o->y.raw += -0x18000;
            if ((SPAD.s1f8 & 0xf) == 0)
                SfxPlay2(0x1d, 0);
        } else if (*k & 0x40) {
            PlayerSetAnimIfChanged(o, 0xc);
            if ((SPAD.s1f8 & 0xf) == 0)
                SfxPlay2(0x1d, 0);
            o->y.raw += 0x28000;
            if (o->b69) {
                o->d8c = DAT_801152e8[o->wb0];
                (*(unsigned char*)&o->waa) = 0;
                o->b9e = 0;
                o->step = 0;
                o->state = 0;
                break;
            }
            v = o->h->p.whole;
            if (o->animFrame & 1)
                x = v + 8;
            else
                x = v - 8;
            yy = o->y.p.whole + 0x10;
            p = GRABBED_OBJECT;
            dx = x - (p->h->p.whole - p->box0);
            dy = yy - (p->y.p.whole + (p->box3 - p->box2));
            if ((unsigned short)dx < p->box1) {
                if (o->b69 || tileCollideColumnAtX(o, dx, dy, p->subtype)) {
                    o->d8c = DAT_801152e8[o->wb0];
                    (*(unsigned char*)&o->waa) = 0;
                    o->b9e = 0;
                    o->step = 0;
                    o->state = 0;
                }
            }
        }
        {
            Fix16 *h = o->h;
            v = h->p.whole;
            if (o->animFrame & 1)
                h->p.whole = v - 2;
            else
                h->p.whole = v + 2;
        }
        v = o->h->p.whole;
        if (o->animFrame & 1)
            x = v - 8;
        else
            x = v + 8;
        yy = o->y.p.whole - 0x10;
        p = GRABBED_OBJECT;
        dx = x - (p->h->p.whole - p->box0);
        dy = yy - (p->y.p.whole + (p->box3 - p->box2));
        if ((unsigned short)dx < p->box1) {
            s = columnProbeB(o, dx, dy, p->subtype);
            switch (s) {
            case 0:
                v = 1; (*(unsigned char*)&PLAYER_EXT->w08) = v;
                {
                    Fix16 *h = o->h;
                    short n;
                    v = h->p.whole;
                    if (o->animFrame & 1)
                        n = v + 4;
                    else
                        n = v - 4;
                    h->p.whole = n;
                }
                o->velX = 0;
                o->velY = 0;
                o->wb2 = 0;
                o->velH = 0;
                o->velV = 0;
                (*(unsigned char*)&o->wac) = 1;
                playerSetFallLean(o);
                o->step = 2;
                o->state = 3;
                (*(unsigned char*)&o->waa) = 0;
                break;
            case 2:
                o->b9e = 5;
                o->step = 0x26;
                o->state = 0;
                break;
            }
        }
        break;
    }
    if (SPAD.s1fc & SPAD.s3c6) {
        {
            Fix16 *h; int f;
        ((unsigned char*)&GV2.bb0)[0] = 0;
        f = 1;
        o->b9c = f;
        o->b9e = 0;
        (*(unsigned char*)&o->waa) = 0;
            h = o->h;
            f = o->animFrame & 1;
            v = h->p.whole;
            if (f) h->p.whole = v + 0x10; else h->p.whole = v - 0x10;
        }
        if (GAME.area00_eventControl & 0x40) {
            if (PAD_PRESSED[0] & SPAD.s3c4)
                o->ba7 = 1;
        }
        o->step = 2;
        o->state = 0;
    }
    if (o->b69) {
        SfxPlay3(0x1c, 0x7f);
        (*(unsigned char*)&PLAYER_EXT->w08) = 0;
        o->ba7 = 0;
        (*(unsigned char*)&o->wac) = 0;
        o->b9c = 0;
        o->b9e = 0;
        (*(unsigned char*)&o->waa) = 0;
        o->d8c = DAT_801152e8[o->wb0];
        o->step = 3;
        o->state = 1;
    } else if (probeSidesAndApplyTileResponse(o, 0, 0)) {
        SfxPlay3(0x1c, 0x7f);
        (*(unsigned char*)&PLAYER_EXT->w08) = 0;
        o->ba7 = 0;
        (*(unsigned char*)&o->wac) = 0;
        o->b9c = 0;
        o->b9e = 0;
        (*(unsigned char*)&o->waa) = 0;
        o->d8c = DAT_801152e8[o->wb0];
        o->step = 0;
        o->state = 0;
    }
}
#endif
