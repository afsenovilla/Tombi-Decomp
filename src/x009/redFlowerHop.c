// FUNC 80121e5c 624 X009
// MATCHING 80121e5c 624
#include "spad.h"
#include "TOBJ.H"
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern void applyFrameVelocityY(TObj *);
extern int FUN_8001f9e0(void); /* Rand */
extern short TileCollideAt(TObj *, short, short);
extern char MOVE_TABLE_1[];
extern void *D_8012EA40[];
extern unsigned char RED_FLOWER_RAND_TABLE[];

/* Checks if the object has reached the ground. */
static __inline__ short ground(TObj *o)
{
    if (o->b69 == 1) {
        o->b69 = 0;
        return 1;
    }
    if (TileCollideAt(o, o->h->p.whole, o->y.p.whole + 16)) {
        o->b69 = 0;
        return 1;
    }
    return 0;
}

/* The red flower opens and hops. */
void redFlowerHop(TObj *o)
{
    switch (o->state) {
    case 0:
        o->movetab = MOVE_TABLE_1;
        o->b6a = 1;
        if (o->wb4 != 3) {
            o->wb4 = 3;
            o->wac = 0x12;
            o->state++;
            o->anim = D_8012EA40[0];
            AnimLoadDuration(o);
        } else {
            o->state = 2;
        }
        break;
    case 1:
        if (AnimAdvance(o)) o->state++;
        break;
    case 2:
        if (!o->visible) return;
        if (o->subtype & 0x80) {
            o->state++;
            if (!RED_FLOWER_RAND_TABLE[FUN_8001f9e0() & 7]) o->timer = 0x12c;
            else o->timer = 0x1e0;
        } else {
            unsigned short t; short r;
            t = (*(unsigned short*)((char*)&SPAD.i168 + 2)) - o->h->p.whole + 0x64;
            if (t >= 0xf1) r = 0;
            else { t = (*(unsigned short*)((char*)&SPAD.i16c + 2)) - o->y.p.whole + 0x50; r = t < 0xc9; }
            if (r) {
            if (RED_FLOWER_RAND_TABLE[FUN_8001f9e0() & 7]) o->timer = 0x78;
            else o->timer = 0x3c;
            o->state++;
            }
        }
        break;
    case 3:
        if (--o->timer == 0) {
            o->state = 0;
            o->step++;
        }
        break;
    }
    if (o->visible && !ground(o)) {
        applyFrameVelocityY(o);
    }
}
