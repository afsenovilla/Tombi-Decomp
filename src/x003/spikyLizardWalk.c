// FUNC 80125cf8 1588 X003
// MATCHING 80125cf8 1588
#include "spad.h"
#include "TOBJ.H"
extern short FUN_80040278(TObj *, int, int); /* TileCollideAt */
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern int Rand(void);
extern short isObjectPastReferenceX(TObj *);
extern void applyFrameVelocityXY(TObj *);
extern int spikyLizardCheckWall(TObj *, short);
extern void *SPIKY_LIZARD_ANIMS[];
extern unsigned char SPIKY_LIZARD_ANIM_BOXES[];
extern unsigned char D_80135D54[], D_80135D4C[];
extern unsigned short D_80135D2C[];
extern char MOVE_TABLE_3[], D_80077CE8[];

#define SET() \
    { unsigned char *p; \
    o->anim = SPIKY_LIZARD_ANIMS[o->wac]; \
    p = &SPIKY_LIZARD_ANIM_BOXES[o->wac * 4]; \
    o->box0 = *p++; \
    o->box1 = *p++; \
    o->box2 = *p++; \
    o->box3 = *p++; \
    AnimLoadDuration(o); }

#define SLOPE(o, Y) \
    if (o->b69 == 1) { \
        o->b69 = 0; \
    } else if (FUN_80040278(o, o->h->p.whole, Y)) { \
        if (o->wac >= 0xc) { \
            o->d8c = 0; \
        } else { \
            unsigned int v = (((*(unsigned short*)&SPAD.s27e) << 2) + o->d8c) & 0xff; \
            if (v != 0) { \
                if (v < 0x80) o->d8c = o->d8c - 1; \
                else o->d8c = o->d8c + 1; \
                o->d8c = *(unsigned char *)&o->d8c; \
            } \
        } \
    }

/* Checks if the player is near enough to the object. */
static __inline__ short near(TObj *o)
{
    short lim = 0xc0;
    unsigned short a;
    a = (unsigned short)((*(unsigned short*)((char*)&SPAD.i170 + 2)) - o->d->p.whole + 0x2d);
    if ((unsigned int)a >= 0x5b) return 0;
    a = (unsigned short)((*(unsigned short*)((char*)&SPAD.i168 + 2)) - o->h->p.whole + 0x60);
    if (a > lim) return 0;
    return (unsigned short)((*(unsigned short*)((char*)&SPAD.i16c + 2)) - o->y.p.whole + 0x40) <= lim - 0x40;
}

/* The spiky lizard walks. */
void spikyLizardWalk(TObj *o)
{
    short *w = &o->wb4;
    int t;

    switch (o->substep) {
    case 0:
        if (isObjectPastReferenceX(o) != o->animFrame) {
            o->substep = 3;
            if (*w) {
                o->movetab = MOVE_TABLE_3;
                o->wac = 0xf;
            } else {
                o->wac = 0x1e;
                o->movetab = D_80077CE8;
            }
            goto set;
        } else {
            o->substep++;
        }
        break;
    case 1:
        o->substep++;
        if (*w) {
            t = D_80135D54[Rand() & 7];
            o->movetab = MOVE_TABLE_3;
            o->wac = 8;
        } else {
            t = D_80135D4C[Rand() & 7];
            o->wac = 1;
            o->movetab = D_80077CE8;
        }
    t1:
        o->timer = t;
        goto set;
    case 2:
        if (--o->timer == -1) {
            if (near(o) && (Rand() & 1)) {
                o->state++;
                o->substep = 0;
                break;
            }
            o->substep = 5;
            if (*w) {
                t = D_80135D4C[Rand() & 7];
                o->wac = 7;
                o->movetab = MOVE_TABLE_3;
                goto t1;
            } else {
                t = D_80135D2C[Rand() & 7];
                o->wac = 0;
                o->movetab = D_80077CE8;
                goto t1;
            }
        }
        applyFrameVelocityXY(o);
        AnimAdvance(o);
        SLOPE(o, (short)(o->y.p.whole + 0xe));
        if (spikyLizardCheckWall(o, o->animFrame)) {
            o->substep++;
            if (*w) o->wac = 0xf;
            else o->wac = 0x1e;
            goto set;
        }
        if (!o->visible) goto off;
        break;
    case 3:
        if (AnimAdvance(o)) {
            o->w22 = 0x1e;
            o->animFrame = 1 - o->animFrame;
            o->substep++;
            if (*w) o->wac = 8;
            else o->wac = 0;
            goto set;
        }
        break;
    case 4:
        if (--o->w22 == -1) {
            if (*w) {
                o->wac = 8;
                o->timer = D_80135D54[Rand() & 7];
            } else {
                o->wac = 1;
                o->timer = D_80135D4C[Rand() & 7];
            }
            o->substep = 2;
        }
        break;
    case 5:
        {
            short yy = o->y.p.whole;
            o->y.p.whole = yy + 1;
            SLOPE(o, (short)(yy + 0xf));
        }
        if (o->visible) {
            if (--o->timer == -1) {
                if ((Rand() & 1) != o->animFrame) {
                    o->substep = 3;
                    if (*w) o->wac = 0xf;
                    else o->wac = 0x1e;
                set:
                    SET();
                } else {
                    o->substep = 1;
                }
            }
        } else {
        off:
            if (*w == 0 || (unsigned short)(o->h->p.whole - (*(unsigned short*)((char*)&SPAD.i174 + 2)) + 0x70) >= 0x220 ||
                (unsigned short)(SPAD.s186 - o->y.p.whole + 0x70) >= 0x1c0) {
                o->state = 0;
                o->substep = 0;
            }
        }
        break;
    }
}
