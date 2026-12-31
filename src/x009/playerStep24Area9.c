// FUNC 8011d7e0 1668 X009
// MATCHING 8011d7e0 1668
// VERSION SLPS_01144 x09 8011C924 1668
#if defined(VERSION_SLPS_01144)
#include "spad.h"
#include "gv6.h"
/* debt: char pad[4] (frame), "& 0xffff & 0xff" keeps sra, volatile pad read in case 2 */
#include "TOBJ.H"
typedef struct {
    char p0;
    unsigned char b01;
    short w02;
    char p4[4];
    unsigned char b08, b09;
    char pa[2];
    short w0c, w0e;
    char p10[0x28 - 0x10];
    unsigned short w28, w2a;
    char p2c[2];
    unsigned short w2e;
} PL;

extern PL *PLAYER_EXT;
extern TObj *GRABBED_OBJECT;
extern char D_80011108[];
extern void playerAdvanceSpinAngle(TObj *);
extern void PlayerSetAnimIfChanged(TObj *, int);
extern void playerReleaseBittenAndClearFlags(TObj *);
extern void playerCheckPerchLanding(TObj *);
extern void SfxPlay3(int, int);
extern void AnimJump(TObj *, int);
extern void AnimAdvance(TObj *);
extern void playerSetAnimPairB(TObj *);
extern void playerStep24PlaceOnCircle(TObj *, short, short);
extern void columnProbeB(TObj *, short, short, int);

/* Moves a position to the side the player looks at. */
static __inline__ short adj(TObj *o, short k)
{
    int v = o->h->p.whole;
    if (o->animFrame & 1) return v - k;
    return v + k;
}

#define ADJ4() \
    { \
        Fix16 *h; \
        int v; \
        h = o->h; \
        v = h->p.whole; \
        h->p.whole = (o->animFrame & 1) ? v - 4 : v + 4; \
    }

#define RELEASE(k) \
    { \
        short x, y; \
        TObj *e; \
        x = adj(o, k); \
        e = GRABBED_OBJECT; \
        y = o->y.p.whole - 0x10; \
        x = x - (e->h->p.whole - e->box0); \
        y = y - (e->y.p.whole + (e->box3 - e->box2)); \
        if ((unsigned short)x < e->box1) columnProbeB(o, x, y, e->subtype); \
    }

/* Player step of area 9: spins around a flower platform's edge while it moves. */
void playerStep24Area9(TObj *o)
{
    PL *p;
    short s1, s2;
    char pad[4];

    switch (o->state) {
    case 0:
        p = PLAYER_EXT;
        o->wb6 = -0x420;
        p->w02 = 0x10;
        p->w0e = 0;
        o->wb2 = 2;
        p->b08 = 0;
        PLAYER_EXT->b09 = 0;
        PLAYER_EXT->w0c = 0;
        PLAYER_EXT->w28 = 0xffff;
        PLAYER_EXT->w2a = 0xffff;
        *(unsigned char *)&o->waa = 1;
        o->velH = 0;
        o->velV = 0;
        o->wb0 = 0;
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        playerReleaseBittenAndClearFlags(o);
        *(unsigned char *)&o->waa = 0;
        o->anim = D_80011108;
        AnimJump(o, 0);
        o->d30 = o->h->p.whole;
        o->d34 = o->y.p.whole - 4;
        SfxPlay3(4, 0x7f);
        o->state++;
    case 1:
        playerAdvanceSpinAngle(o);
        if (o->wb6 == 0 && PLAYER_EXT->w0e > 0) {
            o->wb2--;
            playerSetAnimPairB(o);
        }
        s1 = o->wb6 >> 4;
        p = PLAYER_EXT;
        p->w2e = 0xffff;
        p->b01 = 0x12;
        playerStep24PlaceOnCircle(o, s2, s1);
        if (o->wb2 < 2) o->state++;
        break;
    case 2:
        playerAdvanceSpinAngle(o);
        if (o->wb6 == 0) {
            p = PLAYER_EXT;
            if (p->w0e > 0) {
                o->wb2--;
                playerSetAnimPairB(o);
            } else {
                p->b09 = 1;
            }
        }
        PlayerSetAnimIfChanged(o, 7);
        AnimAdvance(o);
        s1 = o->wb6 >> 4;
        s2 = (s1 & 0xffff & 0xff) >> 2;
        playerStep24PlaceOnCircle(o, s2, s1);
        if (o->wb2 == 0) {
            o->d8c = 0;
            {
                Fix16 *h = o->h;
                int w = o->w74;
                h->p.whole = (o->animFrame & 1) ? w - 8 : w + 8;
            }
            o->y.p.whole = o->w76 + 0xc;
            o->state++;
        }
        if (PLAYER_EXT->b09 == 0) break;
        playerStep24PlaceOnCircle(o, s2, s1);
        if (((unsigned short*)&GV6.s70)[0] & SPAD.s3c6) {
            PLAYER_EXT->b09 = 0;
            o->step = 0x27;
            o->state = 0;
        }
        if (((unsigned short*)&GV6.s70)[0] & 0x1000) {
            PLAYER_EXT->b09 = 0;
            ADJ4();
            RELEASE(4);
            o->step = 0x27;
            o->state = 0;
        }
        if (*(volatile unsigned short *)((unsigned short*)&GV6.s70) & 0x4000) {
            ADJ4();
            RELEASE(8);
            PLAYER_EXT->b09 = 0;
            o->b9e = 6;
            o->step = 0xd;
            o->state = 0;
            o->y.p.whole += 9;
        }
        break;
    case 3:
        o->h->p.whole += GRABBED_OBJECT->velX;
        o->y.p.whole += GRABBED_OBJECT->velY;
        AnimAdvance(o);
        if (((unsigned short*)&GV6.s70)[0] & SPAD.s3c6) {
            PLAYER_EXT->b09 = 0;
            o->step = 0x27;
            o->state = 0;
        }
        if (((unsigned short*)&GV6.s70)[0] & 0x1000) {
            PLAYER_EXT->b09 = 0;
            o->step = 0x27;
            o->state = 0;
        }
        if (((unsigned short*)&GV6.s70)[0] & 0x4000) {
            o->y.p.whole += 9;
            ADJ4();
            RELEASE(8);
            PLAYER_EXT->b09 = 0;
            o->b9e = 6;
            o->step = 0x25;
            o->state = 0;
        }
        break;
    }
    playerCheckPerchLanding(o);
}
#else
#include "spad.h"
#include "gv6.h"
/* debt: char pad[4] (frame), "& 0xffff & 0xff" keeps sra, volatile pad read in case 2 */
#include "TOBJ.H"
typedef struct {
    char p0;
    unsigned char b01;
    short w02;
    char p4[4];
    unsigned char b08, b09;
    char pa[2];
    short w0c, w0e;
    char p10[0x28 - 0x10];
    unsigned short w28, w2a;
    char p2c[2];
    unsigned short w2e;
} PL;

extern PL *PLAYER_EXT;
extern TObj *GRABBED_OBJECT;
extern char D_80011108[];
extern void playerAdvanceSpinAngle(TObj *);
extern void PlayerSetAnimIfChanged(TObj *, int);
extern void playerReleaseBittenAndClearFlags(TObj *);
extern void playerCheckPerchLanding(TObj *);
extern void SfxPlay3(int, int);
extern void AnimJump(TObj *, int);
extern void AnimAdvance(TObj *);
extern void playerSetAnimPairB(TObj *);
extern void playerStep24PlaceOnCircle(TObj *, short, short);
extern void columnProbeB(TObj *, short, short, int);

/* Moves a position to the side the player looks at. */
static __inline__ short adj(TObj *o, short k)
{
    int v = o->h->p.whole;
    if (o->animFrame & 1) return v - k;
    return v + k;
}

#define ADJ4() \
    { \
        Fix16 *h; \
        int v; \
        h = o->h; \
        v = h->p.whole; \
        h->p.whole = (o->animFrame & 1) ? v - 4 : v + 4; \
    }

#define RELEASE(k) \
    { \
        short x, y; \
        TObj *e; \
        x = adj(o, k); \
        e = GRABBED_OBJECT; \
        y = o->y.p.whole - 0x10; \
        x = x - (e->h->p.whole - e->box0); \
        y = y - (e->y.p.whole + (e->box3 - e->box2)); \
        if ((unsigned short)x < e->box1) columnProbeB(o, x, y, e->subtype); \
    }

/* Player step of area 9: spins around a flower platform's edge while it moves. */
void playerStep24Area9(TObj *o)
{
    PL *p;
    short s1, s2;
    char pad[4];

    switch (o->state) {
    case 0:
        p = PLAYER_EXT;
        o->wb6 = -0x420;
        p->w02 = 0x10;
        p->w0e = 0;
        o->wb2 = 2;
        p->b08 = 0;
        PLAYER_EXT->b09 = 0;
        PLAYER_EXT->w0c = 0;
        PLAYER_EXT->w28 = 0xffff;
        PLAYER_EXT->w2a = 0xffff;
        *(unsigned char *)&o->waa = 1;
        o->velH = 0;
        o->velV = 0;
        o->wb0 = 0;
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        playerReleaseBittenAndClearFlags(o);
        *(unsigned char *)&o->waa = 0;
        o->anim = D_80011108;
        AnimJump(o, 0);
        o->d30 = o->h->p.whole;
        o->d34 = o->y.p.whole - 4;
        SfxPlay3(4, 0x7f);
        o->state++;
    case 1:
        playerAdvanceSpinAngle(o);
        if (o->wb6 == 0 && PLAYER_EXT->w0e > 0) {
            o->wb2--;
            playerSetAnimPairB(o);
        }
        s1 = o->wb6 >> 4;
        p = PLAYER_EXT;
        p->w2e = 0xffff;
        p->b01 = 0x12;
        playerStep24PlaceOnCircle(o, s2, s1);
        if (o->wb2 < 2) o->state++;
        break;
    case 2:
        playerAdvanceSpinAngle(o);
        if (o->wb6 == 0) {
            p = PLAYER_EXT;
            if (p->w0e > 0) {
                o->wb2--;
                playerSetAnimPairB(o);
            } else {
                p->b09 = 1;
            }
        }
        PlayerSetAnimIfChanged(o, 7);
        AnimAdvance(o);
        s1 = o->wb6 >> 4;
        s2 = (s1 & 0xffff & 0xff) >> 2;
        playerStep24PlaceOnCircle(o, s2, s1);
        if (o->wb2 == 0) {
            o->d8c = 0;
            {
                Fix16 *h = o->h;
                int w = o->w74;
                h->p.whole = (o->animFrame & 1) ? w - 8 : w + 8;
            }
            o->y.p.whole = o->w76 + 0xc;
            o->state++;
        }
        if (PLAYER_EXT->b09 == 0) break;
        playerStep24PlaceOnCircle(o, s2, s1);
        if (((unsigned short*)&GV6.s70)[0] & SPAD.s3c6) {
            PLAYER_EXT->b09 = 0;
            o->step = 0x27;
            o->state = 0;
        }
        if (((unsigned short*)&GV6.s70)[0] & 0x10) {
            PLAYER_EXT->b09 = 0;
            ADJ4();
            RELEASE(4);
            o->step = 0x27;
            o->state = 0;
        }
        if (*(volatile unsigned short *)((unsigned short*)&GV6.s70) & 0x40) {
            ADJ4();
            RELEASE(8);
            PLAYER_EXT->b09 = 0;
            o->b9e = 6;
            o->step = 0xd;
            o->state = 0;
            o->y.p.whole += 9;
        }
        break;
    case 3:
        o->h->p.whole += GRABBED_OBJECT->velX;
        o->y.p.whole += GRABBED_OBJECT->velY;
        AnimAdvance(o);
        if (((unsigned short*)&GV6.s70)[0] & SPAD.s3c6) {
            PLAYER_EXT->b09 = 0;
            o->step = 0x27;
            o->state = 0;
        }
        if (((unsigned short*)&GV6.s70)[0] & 0x10) {
            PLAYER_EXT->b09 = 0;
            o->step = 0x27;
            o->state = 0;
        }
        if (((unsigned short*)&GV6.s70)[0] & 0x40) {
            o->y.p.whole += 9;
            ADJ4();
            RELEASE(8);
            PLAYER_EXT->b09 = 0;
            o->b9e = 6;
            o->step = 0x25;
            o->state = 0;
        }
        break;
    }
    playerCheckPerchLanding(o);
}
#endif
