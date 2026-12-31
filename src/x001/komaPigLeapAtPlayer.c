// FUNC 8012bd6c 896 X001
// MATCHING 8012bd6c 896
#include "spad.h"
#include "TOBJ.H"

typedef struct { short w0; unsigned short w2; short w4; unsigned short w6; } AH;

extern AH *KOMA_PIG_ANIMS[];
extern unsigned char KOMA_PIG_ANIM_BOXES[];
extern char MOVE_TABLE_2[];
extern int Rand(void);
extern void ObjSetFacingToPlayer(TObj *o);
extern void applyFrameVelocityXY(TObj *o);
extern void func_8012BB18(TObj *o); /* AnimAdvanceWithBox */
extern short TileCollideAt(TObj *o, short x, short y);
extern void spawnGroundDebris(short, int, int, int);

/* Checks if the object that falls has reached the ground. */
static __inline__ int land2(TObj *o)
{
    short t;
    short w;

    if (o->b69 == 1) {
        o->d8c = 0;
        o->wb2 = 0;
        o->b69 = 0;
        o->wae = -1;
        o->b9c = 0;
        return 1;
    }
    if (TileCollideAt(o, o->h->p.whole, o->y.p.whole + 0x10)) {
        t = SPAD.s27e;
        if (t < 0) t = -t;
        if (t >= 9) t = 8;
        if (SPAD.s27e < 0) t = -t;
        o->d8c = -t & 0xff;
        o->wb2 = t;
        w = SPAD.s284;
        o->wb6 = (-t << 2) & 0xff;
        o->b9c = 0;
        o->wae = w;
        return 1;
    }
    return 0;
}

/* The Koma pig turns to the player and jumps at them. */
void komaPigLeapAtPlayer(TObj *o)
{
    unsigned char *p1, *p2;
    int r;

    switch (o->substep) {
    case 0:
        o->b9d = 0;
        r = Rand() & 1;
        if (o->b0c == 0) r = 0;
        if (r == 0) {
            o->substep = 2;
            ObjSetFacingToPlayer(o);
            break;
        }
        o->timer = 0x3c;
        o->wac = 1;
        o->substep++;
        o->anim = KOMA_PIG_ANIMS[1];
        p1 = &KOMA_PIG_ANIM_BOXES[((AH *)o->anim)->w2 * 4];
        o->box0 = *p1++;
        o->box1 = *p1++;
        o->box2 = *p1++;
        o->box3 = *p1;
        o->animTimer = ((AH *)o->anim)->w6 & 0x3fff;
    case 1:
        func_8012BB18(o);
        if (--o->timer != -1) break;
        o->substep++;
        ObjSetFacingToPlayer(o);
    case 2:
        o->movetab = MOVE_TABLE_2;
        o->wac = 0;
        o->substep++;
        o->anim = KOMA_PIG_ANIMS[0];
        p2 = &KOMA_PIG_ANIM_BOXES[((AH *)o->anim)->w2 * 4];
        o->box0 = *p2++;
        o->box1 = *p2++;
        o->box2 = *p2++;
        o->box3 = *p2;
        o->animTimer = ((AH *)o->anim)->w6 & 0x3fff;
    case 3:
        applyFrameVelocityXY(o);
        func_8012BB18(o);
        land2(o);
        if (o->h->p.whole >= 0x943) {
            o->active = 2;
            o->b04 = 3;
            if (o->visible) {
                spawnGroundDebris(o->h->p.whole + 10, 0x2e, o->d->p.whole, 1);
                spawnGroundDebris(o->h->p.whole - 10, 0x2e, o->d->p.whole, 1);
            }
        }
        if (o->animFrame) {
            if (o->wb2 > 0) break;
        } else {
            if (o->wb2 < 0) break;
        }
        o->state = 8;
        o->substep = 0;
        break;
    }
}
