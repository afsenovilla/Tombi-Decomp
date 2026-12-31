// FUNC 80111f58 684 X000
// MATCHING 80111f58 684
// VERSION SLPS_01144 x00 801112B8 684
// VERSION SLPM_80165 x00 8010C560 684
#if defined(VERSION_SLPS_01144)
// Japanese version of PAL x000 80111F58 (treasureChestFollowCarrier.c): 7 -> 5.
#include "TOBJ.H"
extern int ObjCullRegister(TObj *);
extern void treasureChestTossMove(TObj *);
extern short PLAYER_H_WHOLE;
extern short DAT_1f80016ab[];
extern short DAT_8007a1f0[];
extern short COS_TABLE[];

/* Treasure chest: follows the object that carries it, and is thrown when that object is hit. */
void treasureChestFollowCarrier(TObj *o)
{
    TObj *p = (TObj *)o->d90;
    unsigned char d;
    int w;
    short v;

    o->h->p.whole += p->h->p.whole - o->wb4;
    o->y.p.whole += p->y.p.whole - o->wb6;
    o->wb4 = p->h->p.whole;
    o->wb6 = p->y.p.whole;
    if (ObjCullRegister(o) == 0) return;
    switch (o->step) {
    case 0:
        if (o->visible) o->step++;
        break;
    case 1:
        o->h->p.whole = p->h->p.whole + 0x18;
        o->y.p.whole = p->y.p.whole - 0x10;
        if (PLAYER_H_WHOLE > o->h->p.whole) o->step++;
        break;
    case 2:
        o->h->p.whole = p->h->p.whole + 0x18;
        o->y.p.whole = p->y.p.whole - 0x10;
        if (PLAYER_H_WHOLE < o->h->p.whole + 0x18 && p->d8c > 0x150) break;
        o->velY = 0x100;
        o->b69 = 0;
        o->velX = 0x80;
        o->step++;
        o->w78 = ((o->d38 + 0x800) & 0xfff) >> 4;
        if (o->w78 > 0x80) o->w78 = 0x80;
        w = (unsigned short)o->w78;
        d = o->d8c - 0x80 - w;
        if (d != 0) {
            if (d < 0x80) o->d8c--;
            else o->d8c++;
            o->d8c = *(unsigned char *)&o->d8c;
        }
        v = -o->velX;
        o->velV = v * DAT_8007a1f0[o->w78] >> 12;
        o->velH = v * COS_TABLE[o->w78] >> 12;
    case 3:
        treasureChestTossMove(o);
        if (o->y.p.whole >= -0xae) {
            o->timer = 10;
            o->active = 2;
            o->b04 = 2;
            o->step = 5;
        }
        break;
    }
}
#elif defined(VERSION_SLPM_80165)
// Demo version of PAL x000 80111F58 (treasureChestFollowCarrier.c): last step 5 (PAL 7).
#include "TOBJ.H"
extern int ObjCullRegister(TObj *);
extern void treasureChestTossMove(TObj *);
extern short PLAYER_H_WHOLE;
extern short DAT_1f80016ab[];
extern short DAT_8007a1f0[];
extern short COS_TABLE[];

/* Treasure chest: follows the object that carries it, and is thrown when that object is hit. */
void treasureChestFollowCarrier(TObj *o)
{
    TObj *p = (TObj *)o->d90;
    unsigned char d;
    int w;
    short v;

    o->h->p.whole += p->h->p.whole - o->wb4;
    o->y.p.whole += p->y.p.whole - o->wb6;
    o->wb4 = p->h->p.whole;
    o->wb6 = p->y.p.whole;
    if (ObjCullRegister(o) == 0) return;
    switch (o->step) {
    case 0:
        if (o->visible) o->step++;
        break;
    case 1:
        o->h->p.whole = p->h->p.whole + 0x18;
        o->y.p.whole = p->y.p.whole - 0x10;
        if (PLAYER_H_WHOLE > o->h->p.whole) o->step++;
        break;
    case 2:
        o->h->p.whole = p->h->p.whole + 0x18;
        o->y.p.whole = p->y.p.whole - 0x10;
        if (PLAYER_H_WHOLE < o->h->p.whole + 0x18 && p->d8c > 0x150) break;
        o->velY = 0x100;
        o->b69 = 0;
        o->velX = 0x80;
        o->step++;
        o->w78 = ((o->d38 + 0x800) & 0xfff) >> 4;
        if (o->w78 > 0x80) o->w78 = 0x80;
        w = (unsigned short)o->w78;
        d = o->d8c - 0x80 - w;
        if (d != 0) {
            if (d < 0x80) o->d8c--;
            else o->d8c++;
            o->d8c = *(unsigned char *)&o->d8c;
        }
        v = -o->velX;
        o->velV = v * DAT_8007a1f0[o->w78] >> 12;
        o->velH = v * COS_TABLE[o->w78] >> 12;
    case 3:
        treasureChestTossMove(o);
        if (o->y.p.whole >= -0xae) {
            o->timer = 10;
            o->active = 2;
            o->b04 = 2;
            o->step = 5;
        }
        break;
    }
}
#else
#include "TOBJ.H"
extern int ObjCullRegister(TObj *);
extern void treasureChestTossMove(TObj *);
extern short PLAYER_H_WHOLE;
extern short DAT_1f80016ab[];
extern short DAT_8007a1f0[];
extern short COS_TABLE[];

/* Treasure chest: follows the object that carries it, and is thrown when that object is hit. */
void treasureChestFollowCarrier(TObj *o)
{
    TObj *p = (TObj *)o->d90;
    unsigned char d;
    int w;
    short v;

    o->h->p.whole += p->h->p.whole - o->wb4;
    o->y.p.whole += p->y.p.whole - o->wb6;
    o->wb4 = p->h->p.whole;
    o->wb6 = p->y.p.whole;
    if (ObjCullRegister(o) == 0) return;
    switch (o->step) {
    case 0:
        if (o->visible) o->step++;
        break;
    case 1:
        o->h->p.whole = p->h->p.whole + 0x18;
        o->y.p.whole = p->y.p.whole - 0x10;
        if (PLAYER_H_WHOLE > o->h->p.whole) o->step++;
        break;
    case 2:
        o->h->p.whole = p->h->p.whole + 0x18;
        o->y.p.whole = p->y.p.whole - 0x10;
        if (PLAYER_H_WHOLE < o->h->p.whole + 0x18 && p->d8c > 0x150) break;
        o->velY = 0x100;
        o->b69 = 0;
        o->velX = 0x80;
        o->step++;
        o->w78 = ((o->d38 + 0x800) & 0xfff) >> 4;
        if (o->w78 > 0x80) o->w78 = 0x80;
        w = (unsigned short)o->w78;
        d = o->d8c - 0x80 - w;
        if (d != 0) {
            if (d < 0x80) o->d8c--;
            else o->d8c++;
            o->d8c = *(unsigned char *)&o->d8c;
        }
        v = -o->velX;
        o->velV = v * DAT_8007a1f0[o->w78] >> 12;
        o->velH = v * COS_TABLE[o->w78] >> 12;
    case 3:
        treasureChestTossMove(o);
        if (o->y.p.whole >= -0xae) {
            o->timer = 10;
            o->active = 2;
            o->b04 = 2;
            o->step = 7;
        }
        break;
    }
}
#endif
