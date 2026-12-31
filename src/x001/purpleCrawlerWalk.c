// FUNC 801285e4 1096 X001
// MATCHING 801285e4 1096
#include "spad.h"
#include "TOBJ.H"
typedef struct { short w0, w2, w4, w6, w8; } S;
extern unsigned char PURPLE_CRAWLER_RAND_TABLE[];
extern unsigned char PURPLE_CRAWLER_WALK_RAND_TABLE[];
extern char D_80077CE8[];
extern char MOVE_TABLE_1[];
extern void *D_8013FC74[];
extern short COLLISION_HIT_HEIGHT;
extern short COLLISION_HIT_SURFACE;
extern short COS_TABLE[];
extern short D_8007A1F0[];
extern int Rand(void);
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern void SfxPlay(int);
extern void applyFrameVelocityXY(TObj *);
extern short probeWallAt(TObj *, short, short, int);
extern short FUN_80040278(TObj *, short, short); /* TileCollideAt */
extern void purpleCrawlerChooseStep(TObj *);

/* Checks if there is a wall in front of the object. */
static __inline__ short chk(TObj *o)
{
    S *q = (S *)&o->wb4;
    int f;
    short d;

    if ((o->b9d & 2) && o->animFrame == (o->b9d & 1)) {
        o->wba = 1;
        return 1;
    }
    f = o->animFrame & 1;
    if ((unsigned short)f) d = -0x10;
    else d = 0x10;
    if (probeWallAt(o, o->h->p.whole + d, o->y.p.whole, f)) {
        q->w6 = 0;
        return 1;
    }
    return 0;
}

/* Handles the landing on the ground. */
static __inline__ int land(TObj *o)
{
    if (o->b69 == 1) {
        o->wae = -1;
        o->wb2 = 0;
        o->b69 = 0;
        o->wba = 1;
        return 1;
    }
    if (FUN_80040278(o, o->h->p.whole, o->y.p.whole + 0x10)) {
        o->b69 = 0;
        o->wba = 0;
        o->wb2 = COLLISION_HIT_HEIGHT;
        o->wae = COLLISION_HIT_SURFACE;
        o->d8c = (-COLLISION_HIT_HEIGHT << 2) & 0xff;
        return 1;
    }
    return 0;
}

/* The purple crawler walks for a random time. */
void purpleCrawlerWalk(TObj *o)
{
    S *p = (S *)&o->wb4;

    switch (o->state) {
    case 0:
        o->b9c = 0;
        if (PURPLE_CRAWLER_RAND_TABLE[Rand() & 0xf])
            o->movetab = D_80077CE8;
        else
            o->movetab = MOVE_TABLE_1;
        if (PURPLE_CRAWLER_WALK_RAND_TABLE[Rand() & 7]) {
            o->timer = 300;
            o->ba7 = 0;
        } else {
            o->timer = 200;
            o->ba7 = 1;
        }
        o->wac = 1;
        o->anim = D_8013FC74[0];
        AnimLoadDuration(o);
        o->state++;
        p->w8 = 0;
        break;
    case 1:
        if (--o->timer == -1) {
            o->timer = 0x80;
            o->state++;
            break;
        }
        AnimAdvance(o);
        if (o->visible && ((SPAD.s1f8 + SPAD.i198) & 0xf) == 0)
            SfxPlay(0x5e);
        if (p->w6) {
            int t = o->d8c;
            unsigned short a;
            short s = *(short *)o->movetab;
            a = t;
            if (o->animFrame) a = t + 0x80;
            a &= 0xff;
            o->h->raw += (COS_TABLE[a] * s) >> 4;
            o->y.raw += (D_8007A1F0[a] * s) >> 4;
            o->y.p.whole += 2;
            if (chk(o) && p->w6 == 0) {
                p->w8 = 0;
                o->step = 2;
                o->state = 0;
                o->wb0 = 0;
                break;
            }
        } else {
            o->b9c = 1;
            applyFrameVelocityXY(o);
            if (chk(o)) {
                p->w8 = 0;
                o->step = 2;
                o->state = 0;
                o->wb0 = 0;
                break;
            }
        }
        if (!land(o)) {
            p->w8 = 0;
            o->step = 2;
            o->state = 0;
            o->wb0 = 1;
        }
        break;
    case 2:
        purpleCrawlerChooseStep(o);
        o->state = 0;
        o->ba7 = 0;
        break;
    }
}
