// FUNC 8012632c 2108 X003
// MATCHING 8012632c 2108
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
extern char MOVE_TABLE_1[], MOVE_TABLE_0[];

/* Sets the current animation of the enemy together with its collision box. */
static __inline__ void set(TObj *o)
{
    unsigned char *p;
    o->anim = SPIKY_LIZARD_ANIMS[o->wac];
    p = &SPIKY_LIZARD_ANIM_BOXES[o->wac * 4];
    o->box0 = *p++;
    o->box1 = *p++;
    o->box2 = *p;
    o->box3 = p[1];
    AnimLoadDuration(o);
}

#define SET() set(o)

/* Goes to the next step with a timer and an animation. */
static __inline__ void go3(TObj *o, short w, short n)
{
    unsigned char t = o->substep;
    t++;
    o->substep = t;
    o->w22 = w;
    o->wac = n;
    set(o);
}

/* Turns the enemy to the slope of the ground. */
static __inline__ void slope(TObj *o)
{
    unsigned int v;

    if (o->b69 == 1) {
        o->b69 = 0;
    } else if (FUN_80040278(o, o->h->p.whole, (short)(o->y.p.whole + 0xe))) {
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

/* Checks if the player is near enough to the object. */
static __inline__ int near(TObj *o)
{
    unsigned short t;
    short lim = 0x40;
    t = (*(unsigned short*)((char*)&SPAD.i170 + 2)) - o->d->p.whole + 0x2d;
    if (t >= 0x5b) return 0;
    t = (*(unsigned short*)((char*)&SPAD.i168 + 2)) - o->h->p.whole + 0x20;
    if (t > lim) return 0;
    t = (*(unsigned short*)((char*)&SPAD.i16c + 2)) - o->y.p.whole + 0xa0;
    return t <= lim + 0xa0;
}

/* The spiky lizard runs or rolls. */
void spikyLizardRun(TObj *o)
{
    short *w = &o->wb4;

    switch (o->substep) {
    case 0:
        o->substep++;
        o->timer = D_80135D54[Rand() & 7];
        if (*w != 0) o->wac = 7;
        else o->wac = 0x1e;
        SET();
        break;
    case 1:
        o->y.p.whole++;
        slope(o);
        if (--o->timer == -1)
            o->substep++;
        break;
    case 2:
        if (*w != 0) {
            w[1] = 1;
            o->substep = 7;
            o->wac = 0xd;
            o->d8c = 0;
        } else {
            o->wac = 0x1b;
            o->substep++;
        }
        SET();
        break;
    case 3:
        if (AnimAdvance(o)) {
            o->movetab = MOVE_TABLE_1;
            o->timer = D_80135D4C[Rand() & 7];
            if (isObjectPastReferenceX(o) != o->animFrame) {
                o->w22 = 0x1e;
                o->substep = 5;
                o->wac = 0x1d;
            } else {
                o->wac = 3;
                o->substep++;
            }
            SET();
        }
        break;
    case 4:
        if (--o->timer != -1) {
        applyFrameVelocityXY(o);
        AnimAdvance(o);
        slope(o);
        if (spikyLizardCheckWall(o, o->animFrame)) {
            go3(o, 0x3c, 0x1d);
        } else if (((SPAD.s1f8 + SPAD.i198) & 0x3f) == 0 && isObjectPastReferenceX(o) != o->animFrame) {
            go3(o, 0x1e, 0x1d);
        }
        } else {
            o->state = 1;
            o->substep = 2;
        }
        break;
    case 5:
        if (AnimAdvance(o)) {
            o->substep++;
            o->animFrame = 1 - o->animFrame;
            o->wac = 3;
            SET();
        }
        break;
    case 6:
        AnimAdvance(o);
        if (--o->w22 == -1)
            o->substep = 4;
        break;
    case 7:
        if (AnimAdvance(o)) {
            o->timer = D_80135D2C[Rand() & 7];
            w[1] = 1;
            o->movetab = MOVE_TABLE_0;
            o->wac = 0xc;
            SET();
            if (isObjectPastReferenceX(o) != o->animFrame) {
                o->substep = 9;
                o->w22 = 0x14;
            } else {
                o->substep++;
            }
        }
        break;
    case 8:
        if (near(o)) {
            o->substep = 0;
            o->state++;
            break;
        }
        if (--o->timer == 0) {
            o->substep = 10;
            w[1] = 0;
            o->wac = 0xe;
            SET();
            break;
        }
        applyFrameVelocityXY(o);
        AnimAdvance(o);
        slope(o);
        if (spikyLizardCheckWall(o, o->animFrame)) {
            o->w22 = 0x3c;
            o->substep++;
        } else if (((SPAD.s1f8 + SPAD.i198) & 0x3f) == 0 && isObjectPastReferenceX(o) != o->animFrame) {
            o->w22 = 0x1e;
            o->substep++;
        }
        break;
    case 9:
        AnimAdvance(o);
        if (--o->w22 == -1) {
            o->substep--;
            o->animFrame = 1 - o->animFrame;
        }
        break;
    case 10:
        if (AnimAdvance(o)) {
            o->state = 1;
            o->substep = 0;
        }
        break;
    }
}
