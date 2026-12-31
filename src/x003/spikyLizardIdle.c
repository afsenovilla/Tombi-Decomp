// FUNC 801259ac 844 X003
// MATCHING 801259ac 844
#include "spad.h"
#include "TOBJ.H"
extern short FUN_80040278(TObj *, int, int); /* TileCollideAt */
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern int Rand(void);
extern void *SPIKY_LIZARD_ANIMS[];
extern void *D_80139570;
extern unsigned char SPIKY_LIZARD_ANIM_BOXES[];
extern unsigned char D_80135D54[];

/* Moves the object that falls and checks the ground. */
static __inline__ void fall(TObj *o)
{
    short yy;
    unsigned int v;

    yy = o->y.p.whole;
    o->y.p.whole = yy + 1;
    if (o->b69 == 1) {
        o->b69 = 0;
    } else if (FUN_80040278(o, o->h->p.whole, (short)(yy + 0xf))) {
        if (o->wac >= 0xc) {
            o->d8c = 0;
        } else {
            v = (((*(unsigned short*)&SPAD.s27e) << 2) + o->d8c) & 0xff;
            if (v != 0) {
                if (v < 0x80) o->d8c = o->d8c - 1;
                else o->d8c = o->d8c + 1;
                o->d8c = *(unsigned char *)&o->d8c;
            }
        }
    }
}

/* The spiky lizard rests for a while. */
void spikyLizardIdle(TObj *o)
{
    short *w = &o->wb4;

    switch (o->substep) {
    case 0: {
        unsigned char *p;
        o->substep++;
        o->timer = D_80135D54[Rand() & 7];
        if (o->wb4 != 0) o->wac = 7;
        else o->wac = 0x1e;
        o->anim = SPIKY_LIZARD_ANIMS[o->wac];
        p = &SPIKY_LIZARD_ANIM_BOXES[o->wac * 4];
        o->box0 = *p++;
        o->box1 = *p++;
        o->box2 = *p++;
        o->box3 = *p++;
        AnimLoadDuration(o);
        break;
    }
    case 1:
        fall(o);
        if (o->visible) {
            if (--o->timer == -1) {
                o->state = 2;
                o->substep = 0;
            }
        } else if (*w == 0 || (unsigned short)(o->h->p.whole - (*(unsigned short*)((char*)&SPAD.i174 + 2)) + 0x70) >= 0x220 ||
                   (unsigned short)(SPAD.s186 - o->y.p.whole + 0x70) >= 0x1c0) {
            o->state = 0;
            o->substep = 0;
        }
        break;
    case 2: {
        unsigned char *p;
        o->substep++;
        o->wac = 0x1c;
        o->anim = D_80139570;
        p = &SPIKY_LIZARD_ANIM_BOXES[o->wac * 4];
        o->box0 = *p++;
        o->box1 = *p++;
        o->box2 = *p++;
        o->box3 = *p++;
        AnimLoadDuration(o);
        break;
    }
    case 3:
        if (AnimAdvance(o)) o->substep = 0;
        fall(o);
        break;
    }
}
