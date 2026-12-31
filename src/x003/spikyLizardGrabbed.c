// FUNC 80127d48 792 X003
// MATCHING 80127d48 792
// VERSION SLPS_01144 x03 80126BAC 792
#if defined(VERSION_SLPS_01144)
// Japanese version of PAL x003 80127D48 (x003/spikyLizardGrabbed.c): 7 -> 2.
#include "spad.h"
#include "player.h"
#include "TOBJ.H"

extern unsigned char SPIKY_LIZARD_ANIM_BOXES[];
extern unsigned char D_80135D5B[];
extern void *SPIKY_LIZARD_ANIMS[];
extern void spawnItemNotification(int, int);
extern void AnimLoadDuration(TObj *);
extern short TileCollideAt(TObj *, short, short);

/* Sets an animation of the enemy together with its collision box. */
static __inline__ void setAnimN(TObj *o, short n)
{
    unsigned char *p;
    o->wac = n;
    o->anim = SPIKY_LIZARD_ANIMS[n];
    p = &SPIKY_LIZARD_ANIM_BOXES[o->wac * 4];
    o->box0 = *p++;
    o->box1 = *p++;
    o->box2 = *p;
    o->box3 = p[1];
    AnimLoadDuration(o);
}

/* Moves the object that falls and checks the ground. */
static __inline__ void fall(TObj *o)
{
    unsigned int t;
    o->y.p.whole++;
    if (o->b69 == 1) {
        o->b69 = 0;
        return;
    }
    if (TileCollideAt(o, o->h->p.whole, o->y.p.whole + 0xe)) {
        if (o->wac >= 0xc) {
            o->d8c = 0;
        } else {
            t = (((*(unsigned short*)&SPAD.s27e) << 2) + o->d8c) & 0xff;
            if (t) {
                if (t < 0x80) o->d8c--;
                else o->d8c++;
                o->d8c = *(unsigned char *)&o->d8c;
            }
        }
    }
}

/* The player holds the spiky lizard, which shakes. */
void spikyLizardGrabbed(TObj *o)
{
    short *w = &o->wb4;
    unsigned char t;

    switch (o->state) {
    case 0:
        o->b9c = 0;
        spawnItemNotification(2, 6);
        if (w[1] == 0 || w[1] == 5) {
            o->state = 2;
            o->timer = 2;
            setAnimN(o, 9);
        } else {
            o->timer = 2;
            o->state++;
            w[1]++;
            setAnimN(o, D_80135D5B[w[1]]);
        }
        break;
    case 1:
        if (--o->timer == -1) o->state = 0;
        fall(o);
        break;
    case 2:
        if (--o->timer == -1) o->state++;
        fall(o);
        break;
    case 3:
        {
        unsigned char t;
        unsigned char *p;
        ((unsigned char*)&PLAYER.obj.state)[0] = 2;
        ((unsigned char*)&PLAYER.obj.wac)[0] = 3;
        /* debt: volatile load + volatile store create the anti-dependence that keeps lbu before sh wac */
        t = *(volatile unsigned char *)&o->state;
        *(volatile short *)&o->wac = 10;
        o->state = t + 1;
        o->anim = SPIKY_LIZARD_ANIMS[10];
        p = &SPIKY_LIZARD_ANIM_BOXES[o->wac * 4];
        o->box0 = *p++;
        o->box1 = *p++;
        o->box2 = *p;
        o->box3 = p[1];
        AnimLoadDuration(o);
        }
        break;
    case 4:
        break;
    }
}
#else
#include "spad.h"
#include "player.h"
#include "TOBJ.H"

extern unsigned char SPIKY_LIZARD_ANIM_BOXES[];
extern unsigned char D_80135D5B[];
extern void *SPIKY_LIZARD_ANIMS[];
extern void spawnItemNotification(int, int);
extern void AnimLoadDuration(TObj *);
extern short TileCollideAt(TObj *, short, short);

/* Sets an animation of the enemy together with its collision box. */
static __inline__ void setAnimN(TObj *o, short n)
{
    unsigned char *p;
    o->wac = n;
    o->anim = SPIKY_LIZARD_ANIMS[n];
    p = &SPIKY_LIZARD_ANIM_BOXES[o->wac * 4];
    o->box0 = *p++;
    o->box1 = *p++;
    o->box2 = *p;
    o->box3 = p[1];
    AnimLoadDuration(o);
}

/* Moves the object that falls and checks the ground. */
static __inline__ void fall(TObj *o)
{
    unsigned int t;
    o->y.p.whole++;
    if (o->b69 == 1) {
        o->b69 = 0;
        return;
    }
    if (TileCollideAt(o, o->h->p.whole, o->y.p.whole + 0xe)) {
        if (o->wac >= 0xc) {
            o->d8c = 0;
        } else {
            t = (((*(unsigned short*)&SPAD.s27e) << 2) + o->d8c) & 0xff;
            if (t) {
                if (t < 0x80) o->d8c--;
                else o->d8c++;
                o->d8c = *(unsigned char *)&o->d8c;
            }
        }
    }
}

/* The player holds the spiky lizard, which shakes. */
void spikyLizardGrabbed(TObj *o)
{
    short *w = &o->wb4;
    unsigned char t;

    switch (o->state) {
    case 0:
        o->b9c = 0;
        spawnItemNotification(2, 6);
        if (w[1] == 0 || w[1] == 5) {
            o->state = 2;
            o->timer = 2;
            setAnimN(o, 9);
        } else {
            o->timer = 7;
            o->state++;
            w[1]++;
            setAnimN(o, D_80135D5B[w[1]]);
        }
        break;
    case 1:
        if (--o->timer == -1) o->state = 0;
        fall(o);
        break;
    case 2:
        if (--o->timer == -1) o->state++;
        fall(o);
        break;
    case 3:
        {
        unsigned char t;
        unsigned char *p;
        ((unsigned char*)&PLAYER.obj.state)[0] = 2;
        ((unsigned char*)&PLAYER.obj.wac)[0] = 3;
        /* debt: volatile load + volatile store create the anti-dependence that keeps lbu before sh wac */
        t = *(volatile unsigned char *)&o->state;
        *(volatile short *)&o->wac = 10;
        o->state = t + 1;
        o->anim = SPIKY_LIZARD_ANIMS[10];
        p = &SPIKY_LIZARD_ANIM_BOXES[o->wac * 4];
        o->box0 = *p++;
        o->box1 = *p++;
        o->box2 = *p;
        o->box3 = p[1];
        AnimLoadDuration(o);
        }
        break;
    case 4:
        break;
    }
}
#endif
