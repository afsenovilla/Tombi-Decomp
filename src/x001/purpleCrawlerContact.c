// FUNC 801262f8 620 X001
// MATCHING 801262f8 620
// VERSION SLPS_01144 x01 80124CE0 600
#if defined(VERSION_SLPS_01144)
#include "spad.h"
#include "TOBJ.H"

extern unsigned char PLAYER, PLAYER_STATE, PLAYER_SUBSTATE, PLAYER_STEP;
extern short purpleCrawlerOverlapTest(TObj *, TObj *);
extern void spawnImpactEffect(int, int, int, int);
extern void decreaseObjectTimer(TObj *, int);

#define BAC(o) (*(unsigned char *)&(o)->wac)
#define PE4(o) (*(TObj **)((char *)(o) + 0xe4))

/* Contact of the player with the purple crawler: the player lands on it, is hurt or is caught. */
void func_80124CE0(TObj *o, TObj *p)
{
    short r;
    unsigned char k;
    short s;

    r = purpleCrawlerOverlapTest(o, p);
    if (r == -1) return;
    k = BAC(o);
    if (k == 2) s = k;
    else if (p->wac == 0x13) s = 0;
    else s = k;
    switch (s) {
    case 1:
        if (r < 3) {
            p->active = 2;
            p->b6a = 0;
            p->b04 = 2;
            p->step = 1;
            p->state = 0;
            p->animFrame = o->animFrame & 1;
            *(TObj **)((char *)o + 0xd4) = p;
            BAC(o) = 2;
            spawnImpactEffect(2, o->a.p.whole, o->y.p.whole, o->b.p.whole);
            break;
        }
    case 0:
    case 3:
        if (p->active & 2) break;
        if (o->active & 2) break;
        if (r == 3 && p->b6a == 1) {
            if (BAC(o) == 1) BAC(o) = 0;
            p->active = 4;
            p->b6a = 2;
            o->active = 2;
            o->b04 = 1;
            o->step = 0x40;
            o->state = 0;
            o->substep = 0;
            break;
        }
        o->active = 2;
        o->animFrame = p->h->p.whole > o->h->p.whole;
        o->b04 = 2;
        o->step = 0;
        o->state = 0;
        decreaseObjectTimer(o, 1);
        break;
    case 2:
        if (p->active == 3) break;
        p->active = 3;
        if (p->b6a == 2) {
            PLAYER = 1;
            PLAYER_STATE = 1;
            PLAYER_SUBSTATE = 0;
            PLAYER_STEP = 0;
        }
        p->b6a = 0;
        p->b04 = 2;
        p->step = 0;
        p->state = 0;
        p->w7a = o->h->p.whole > p->h->p.whole;
        break;
    }
}
#else
#include "spad.h"
#include "TOBJ.H"

extern unsigned char PLAYER, PLAYER_STATE, PLAYER_SUBSTATE, PLAYER_STEP;
extern short purpleCrawlerOverlapTest(TObj *, TObj *);
extern void spawnImpactEffect(int, int, int, int);
extern void decreaseObjectTimer(TObj *, int);

#define BAC(o) (*(unsigned char *)&(o)->wac)
#define PE4(o) (*(TObj **)((char *)(o) + 0xe4))

/* Contact of the player with the purple crawler: the player lands on it, is hurt or is caught. */
void purpleCrawlerContact(TObj *o, TObj *p)
{
    short r;
    unsigned char k;
    short s;

    r = purpleCrawlerOverlapTest(o, p);
    if (r == -1) return;
    k = BAC(o);
    if (k == 2) s = k;
    else if (p->wac == 0x13) s = 0;
    else s = k;
    switch (s) {
    case 1:
        if (r < 3) {
            p->active = 2;
            p->b6a = 0;
            p->b04 = 2;
            p->step = 1;
            p->state = 0;
            p->animFrame = o->animFrame & 1;
            PE4(o) = p;
            BAC(o) = 2;
            spawnImpactEffect(2, o->a.p.whole, o->y.p.whole, o->b.p.whole);
            break;
        }
    case 0:
    case 3:
        if (p->active & 2) break;
        if (SPAD.b1a4) break;
        if (o->active & 2) break;
        if (r == 3 && p->b6a == 1) {
            if (BAC(o) == 1) BAC(o) = 0;
            p->active = 4;
            p->b6a = 2;
            o->active = 2;
            o->b04 = 1;
            o->step = 0x40;
            o->state = 0;
            o->substep = 0;
            break;
        }
        o->active = 2;
        o->animFrame = p->h->p.whole > o->h->p.whole;
        o->b04 = 2;
        o->step = 0;
        o->state = 0;
        decreaseObjectTimer(o, 1);
        break;
    case 2:
        if (p->active == 3) break;
        p->active = 3;
        if (p->b6a == 2) {
            PLAYER = 1;
            PLAYER_STATE = 1;
            PLAYER_SUBSTATE = 0;
            PLAYER_STEP = 0;
        }
        p->b6a = 0;
        p->b04 = 2;
        p->step = 0;
        p->state = 0;
        p->w7a = o->h->p.whole > p->h->p.whole;
        break;
    }
}
#endif
