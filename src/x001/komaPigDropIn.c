// FUNC 8012eae8 1244 X001
// MATCHING 8012eae8 1244
#include "spad.h"
#include "TOBJ.H"
#include "raw7.h"

typedef struct { short w0; unsigned short w2; short w4; unsigned short w6; } AH;

extern AH *KOMA_PIG_ANIMS[];
extern unsigned char KOMA_PIG_ANIM_BOXES[];
extern char D_80077D30[];
extern short COLLISION_HIT_SURFACE;
extern int isObjectInView(TObj *o);
extern int ObjCullRegister(TObj *o);
extern void applyFrameVelocityY(TObj *o);
extern void applyFrameVelocityXY(TObj *o);
extern void func_8012BB18(TObj *o); /* AnimAdvanceWithBox */
extern short TileCollideAt(TObj *o, short x, short y);

/* Handles the landing on the ground. */
static __inline__ int land(TObj *o, short *q)
{
    short t;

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
        o->wae = COLLISION_HIT_SURFACE;
        q[1] = (-t << 2) & 0xff;
        o->b9c = 0;
        return 1;
    }
    return 0;
}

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
        w = COLLISION_HIT_SURFACE;
        o->wb6 = (-t << 2) & 0xff;
        o->b9c = 0;
        o->wae = w;
        return 1;
    }
    return 0;
}

/* The Koma pig arrives by falling from above. */
void komaPigDropIn(TObj *o)
{
    short *q = &o->wb4;
    unsigned char *p;
    unsigned short d;

    switch (o->state) {
    case 0:
        o->b9d = 0;
        o->b69 = 0;
        o->movetab = D_80077D30;
        S16(o, 0xc4) = o->animFrame;
        if (o->b0c == 0) {
            o->state = 2;
            o->wac = 0;
            o->y.p.whole = ((unsigned short*)&SPAD.s17a)[0] - 0xf0;
        } else {
            if (o->b0c == 2) {
                o->wac = 0xe;
                o->state++;
            } else {
                o->wac = 0;
                o->state++;
            }
        }
        o->anim = KOMA_PIG_ANIMS[o->wac];
        p = &KOMA_PIG_ANIM_BOXES[((AH *)o->anim)->w2 * 4];
        o->box0 = *p++;
        o->box1 = *p++;
        o->box2 = *p++;
        o->box3 = *p;
        o->animTimer = ((AH *)o->anim)->w6 & 0x3fff;
        break;
    case 1:
        if (isObjectInView(o)) o->state++;
        break;
    case 2:
        if (o->b0c == 0) {
            if (o->animFrame == 0) {
                o->h->p.whole = (*(unsigned short*)((char*)&SPAD.i174 + 2)) - 0x10;
                if (o->h->p.whole < 0x3ca) {
                    o->b04 = 3;
                    break;
                }
            } else {
                o->h->p.whole = (*(unsigned short*)((char*)&SPAD.i174 + 2)) + 0x150;
            }
        }
        applyFrameVelocityY(o);
        if (land2(o)) {
            d = q[1];
            o->active = 1;
            o->timer = 0;
            o->d8c = d;
            o->state++;
        }
        break;
    case 3:
        switch (o->b0c) {
        case 0:
            ObjCullRegister(o);
            applyFrameVelocityXY(o);
            func_8012BB18(o);
            land(o, q);
            if ((unsigned short)(o->h->p.whole - 0x30 - (*(unsigned short*)((char*)&SPAD.i174 + 2))) < 0xe0) {
                o->state = 8;
                o->substep = 0;
                o->step++;
                if (o->animFrame) {
                    if (o->wb2 > 0) {
                        o->state = 9;
                        o->substep = 2;
                    }
                } else {
                    if (o->wb2 < 0) {
                        o->state = 9;
                        o->substep = 2;
                    }
                }
            }
            break;
        case 1:
            if (ObjCullRegister(o)) {
                o->state = 9;
                o->substep = 0;
                o->step++;
            }
            break;
        case 2:
            if (ObjCullRegister(o)) func_8012BB18(o);
            break;
        }
        break;
    }
}
