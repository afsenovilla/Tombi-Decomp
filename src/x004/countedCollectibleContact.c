// FUNC 8011f9e0 148 X004
// MATCHING 8011f9e0 148
// VERSION SLPS_01144 x04 8011E4E8 148
#if defined(VERSION_SLPS_01144)
// Japanese version of PAL x004 8011F9E0 (x004/countedCollectibleContact.c): 228 -> 212.
#include "spad.h"
#include "TOBJ.H"
typedef struct {
    TObj o;
    char pc0[0xd4 - 0xc0];
    TObj *de4;
} PL;
#define BAC(o) (*(unsigned char *)&(o)->o.wac)
extern short playerPushOutOfObjectBox(PL *, TObj *);

/* The player lands on a counted collectible, which is then picked up. */
void countedCollectibleContact(PL *o, TObj *p)
{
    short r;
    if (p->b0c != 0) return;
    r = playerPushOutOfObjectBox(o, p);
    if (r == 0) return;
    if (BAC(o) == 1 && r == 1) {
        p->active = 2;
        p->b04 = 2;
        p->step = 1;
        p->state = 0;
        p->b69 = 0;
        o->de4 = p;
        BAC(o) = 2;
    }
    SPAD.s19e = 0;
}
#else
#include "spad.h"
#include "TOBJ.H"
typedef struct {
    TObj o;
    char pc0[0xe4 - 0xc0];
    TObj *de4;
} PL;
#define BAC(o) (*(unsigned char *)&(o)->o.wac)
extern short playerPushOutOfObjectBox(PL *, TObj *);

/* The player lands on a counted collectible, which is then picked up. */
void countedCollectibleContact(PL *o, TObj *p)
{
    short r;
    if (p->b0c != 0) return;
    r = playerPushOutOfObjectBox(o, p);
    if (r == 0) return;
    if (BAC(o) == 1 && r == 1) {
        p->active = 2;
        p->b04 = 2;
        p->step = 1;
        p->state = 0;
        p->b69 = 0;
        o->de4 = p;
        BAC(o) = 2;
    }
    SPAD.s19e = 0;
}
#endif
