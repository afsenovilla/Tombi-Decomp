// FUNC 8012338c 1940 X003
// MATCHING 8012338c 1940
/* Real size 1940 B: includes the csv piece func_801237E4 (828 B), the tail of this function. */
#include "TOBJ.H"

typedef struct { unsigned char b4, b5; unsigned short b6; short b8; } Q;

extern char MOVE_TABLE_2[], MOVE_TABLE_1[], MOVE_TABLE_0[];
extern unsigned short *D_8013877C[], *D_80138764[], *D_80138760[], *D_80138780[], *D_80138784[], *D_80138788[];
extern unsigned char KOMA_PIG_ANIM_BOXES[];
extern void FUN_8001e4f0(int); /* playSFX */
extern void applyAnimVelocityX(TObj *, unsigned short);
extern short probeWallAt(TObj *, short, short, short);
extern int komaPigCheckLanded(TObj *);
extern int AnimAdvanceWithBox(TObj *);
extern void cloneItemPickupObject(TObj *);

#define SETANIM(o, tbl)                                              \
    {                                                                \
        unsigned short *a = tbl[0];                                  \
        o->anim = a;                                                 \
        {                                                            \
            unsigned char *pp = &KOMA_PIG_ANIM_BOXES[a[1] * 4];               \
            o->box0 = *pp++;                                         \
            o->box1 = *pp++;                                         \
            o->box2 = *pp;                                           \
            o->box3 = pp[1];                                         \
        }                                                            \
        o->animTimer = ((unsigned short *)o->anim)[3] & 0x3fff;      \
    }

#define MOVE(o, dv)                                                              \
    {                                                                            \
        Q *r = (Q *)&o->wb4;                                                     \
        if (o->movetab != 0)                                                     \
            applyAnimVelocityX(o, 1 - o->animFrame);                                   \
        if ((o->b9d & 2) && o->animFrame != (o->b9d & 1))                        \
            o->movetab = 0;                                                      \
        if (o->animFrame == 1)                                                   \
            r->b8 = 0x10;                                                        \
        else                                                                     \
            r->b8 = -0x10;                                                       \
        if (probeWallAt(o, o->h->p.whole + r->b8, o->y.p.whole, 1 - o->animFrame)) \
            o->movetab = 0;                                                      \
        o->velV += dv;                                                           \
        o->y.raw += o->velV << 8;                                                \
    }

/* Koma pig hit by a weapon: jumps, falls and gets up again. */
void komaPigHit(TObj *o)
{
    Q *q = (Q *)&o->wb4;
    unsigned char t;

    switch (o->state) {
    case 0:
        FUN_8001e4f0(0xf);
        o->b69 = 0;
        o->animFrame = 1 - o->w7a;
        o->state++;
        o->d8c = 0;
        o->velV = -0x400;
        o->movetab = MOVE_TABLE_2;
        o->b9c = 1;
        o->wac = 0x21;
        SETANIM(o, D_8013877C);
    case 1:
        MOVE(o, 0x40);
        if (o->velV > 0) {
            o->b9c = 2;
            o->b69 = 0;
            o->state++;
        }
        break;
    case 2:
        MOVE(o, 0x40);
        if (komaPigCheckLanded(o)) {
            unsigned char one;
            one = 1;
            if (o->movetab == 0) {
                o->d8c = q->b6;
                o->state = 4;
                o->timer = 0x168;
                o->wac = 0x1b;
                SETANIM(o, D_80138764);
                cloneItemPickupObject(o);
            } else {
                o->active = 3;
                o->b9c = one;
                o->velV = -0x280;
                o->d8c = 0;
                o->movetab = MOVE_TABLE_1;
                o->state++;
                q->b5 = one;
                o->b69 = 0;
                o->wac = 0x1a;
                SETANIM(o, D_80138760);
            }
        }
        break;
    case 3:
        if (o->animFrame)
            o->d8c = (o->d8c - 0x14) & 0xff;
        else
            o->d8c = (o->d8c + 0x14) & 0xff;
        MOVE(o, 0x30);
        if (o->velV > 0) {
            o->b9c = 2;
            if (komaPigCheckLanded(o)) {
                if (o->movetab == 0) {
                    o->d8c = q->b6;
                    o->state = 4;
                    o->timer = 0x168;
                    o->wac = 0x1b;
                    SETANIM(o, D_80138764);
                    cloneItemPickupObject(o);
                } else {
                    t = q->b5;
                    q->b5 = t + 0xff;
                    if (t != 0) {
                        o->velV = ~(o->velV - 0x80) + 1;
                        if (o->velV < 0)
                            o->b9c = 1;
                        if (o->velV < -0x300)
                            o->velV = -0x300;
                        o->movetab = MOVE_TABLE_0;
                    } else {
                        o->d8c = q->b6;
                        o->timer = 0x168;
                        o->wac = 0x1b;
                        o->state++;
                        SETANIM(o, D_80138764);
                        cloneItemPickupObject(o);
                    }
                }
            }
        }
        break;
    case 4:
        if (--o->timer == -1) {
            o->wac = 0x22;
            o->state++;
            SETANIM(o, D_80138780);
        }
        o->y.p.whole += 2;
        komaPigCheckLanded(o);
        break;
    case 5:
        if (AnimAdvanceWithBox(o)) {
            o->timer = 0x78;
            o->wac = 0x23;
            o->state++;
            SETANIM(o, D_80138784);
        }
        o->y.p.whole += 2;
        komaPigCheckLanded(o);
        break;
    case 6:
        AnimAdvanceWithBox(o);
        if (--o->timer == -1) {
            o->timer = 0x3c;
            o->wac = 0x24;
            o->state++;
            SETANIM(o, D_80138788);
        }
        o->y.p.whole += 2;
        komaPigCheckLanded(o);
        break;
    case 7:
        AnimAdvanceWithBox(o);
        if (--o->timer == -1) {
            *(signed char *)&o->b0f = -9;
            o->active = 1;
            o->b04 = 1;
            o->step = 1;
            o->state = 0;
            o->substep = 6;
            o->b69 = 0;
            o->b68 = 0;
            o->b9c = 0;
        }
        o->y.p.whole += 2;
        komaPigCheckLanded(o);
        break;
    }
}
