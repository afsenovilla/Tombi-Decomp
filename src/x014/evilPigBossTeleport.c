// FUNC 8011dc5c 1428 X014
// MATCHING 8011dc5c 1428
#include "spad.h"
#include "gvars.h"
#include "TOBJ.H"
typedef struct { char p0[0xe]; unsigned short w0e; } X;
typedef struct { unsigned char c[4]; } B;
extern volatile unsigned short VIEW_CAMERA_X;
extern volatile unsigned short VIEW_CAMERA_Y;
extern int Rand(void);
extern int AnimAdvance(TObj *);
extern void AnimLoadDuration(TObj *);
extern void FUN_8001f8e4(TObj *); /* ObjSetFacingToPlayer */
extern void spawnEvilPigEffectRing(short, short, short, short);

#define DA8(o) (*(void ***)((char *)(o) + 0xa8))
#define SETBOX(k) \
    { unsigned char *p = (unsigned char *)o->d90; p += (k); \
    o->box0 = *p++; \
    o->box1 = *p++; \
    o->box2 = *p; \
    o->box3 = p[1]; }

/* Checks if the player is near enough. */
static __inline__ int inrange(TObj *o)
{
    if ((unsigned short)(o->h->p.whole - (*(unsigned short*)((char*)&SPAD.i174 + 2)) + 0x10) >= 0x161) return 0;
    return (unsigned short)(SPAD.s186 - o->y.p.whole + 0x10) < 0x101;
}

/* The Evil Pig disappears and appears again at another point of the screen. */
void evilPigBossTeleport(TObj *o)
{
    X *x = (X *)((char *)o + 0xb4);
    int i;
    int found;
    int n;
    int k;
    unsigned short *q;

    switch (o->state) {
    pick:
        o->wae = k;
        found = 1;
        goto next;
    case 0: {
        n = 0;
        q = (unsigned short *)o->d94;
        o->d8c = 0;
        o->wb0 = 0;
        for (k = 0; k < 16; k++) {
            found = (unsigned short)(q[0] - VIEW_CAMERA_X + 0xa0) < 0x141
                && (unsigned short)(q[1] - VIEW_CAMERA_Y + 0x6e) < 0xdd;
            n += found;
            q += 4;
            o->wb0 |= found << k;
        }
        if (n != 0) {
            found = 0;
            for (i = 0; i < 16; i++) {
                k = Rand() & 0xf;
                if ((o->wb0 >> k) & 1) goto pick;
            }
        next:
            if (!found) {
                for (i = 0; i < 16; i++) {
                    if ((o->wb0 >> i) & 1) {
                        o->wae = i;
                        break;
                    }
                }
            }
        } else {
            o->wae = 0;
        }
        o->ba7 = n;
        o->state++;
        spawnEvilPigEffectRing(2, o->a.p.whole, o->y.p.whole, o->b.p.whole);
        break;
    }
    case 1:
        SETBOX(0xc);
        o->wac = 3;
        o->anim = DA8(o)[3];
        AnimLoadDuration(o);
        o->active = 2;
        o->timer = 0x1e;
        o->state++;
        if (x->w0e == 1) {
            GVARS.b3e = 0;
            GVARS.b42 = 0;
            x->w0e = 0;
        }
        break;
    case 2:
        AnimAdvance(o);
        if (--o->timer == -1) {
            SETBOX(0x10);
            o->wac = 4;
            o->anim = DA8(o)[4];
            AnimLoadDuration(o);
            o->velV = -0x400;
            o->timer = 0x1e;
            o->state++;
        }
        if (SPAD.s1f8 & 3) o->visible = 0;
        break;
    case 3:
        if (SPAD.s1f8 & 1) o->visible = 0;
        AnimAdvance(o);
        o->velV += 0x20;
        o->y.raw += o->velV << 8;
        if (o->velV < -0x1ff) break;
        o->visible = 0;
        o->timer = 0x1e;
        o->state++;
        break;
    case 4:
        o->visible = 0;
        if (--o->timer == -1) {
            unsigned char *p;
            q = (unsigned short *)o->d94;
            q += o->wae * 4;
            o->a.p.whole = q[0];
            o->y.p.whole = q[1];
            o->subtype = q[3];
            o->state++;
            p = (unsigned char *)o->d90;
            p += 0x10;
            o->box0 = *p++;
            o->box1 = *p++;
            o->box2 = *p;
            o->box3 = p[1];
            o->wac = 4;
            o->anim = DA8(o)[4];
            AnimLoadDuration(o);
            spawnEvilPigEffectRing(1, o->a.p.whole, o->y.p.whole, o->b.p.whole);
            o->timer = 0x3c;
            FUN_8001f8e4(o);
        }
        break;
    case 5: {
        void *a;
        AnimAdvance(o);
        if (SPAD.s1f8 & 3) o->visible = 0;
        if (--o->timer == -1) {
            if (o->subtype == 1) {
                SETBOX(0);
                o->wac = 0;
                o->anim = DA8(o)[0];
                AnimLoadDuration(o);
            } else {
                SETBOX(8);
                o->wac = 2;
                o->anim = DA8(o)[2];
                AnimLoadDuration(o);
            }
            if (!inrange(o)) {
                o->state = 0;
                o->visible = 0;
            } else {
                o->visible = 1;
                o->active = 1;
                o->state = 0;
                o->substep = 0;
                o->step++;
            }
        }
        break;
    }
    }
}
