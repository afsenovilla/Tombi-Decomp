// FUNC 801200dc 1712 X004
// MATCHING 801200dc 1712
#include "TOBJ.H"
typedef struct { unsigned char _p[0xa]; unsigned char ba, bb; short wc, we; } EX;
extern void applyFrameVelocityX(TObj *);
extern void komaPigCheckWall(TObj *);
extern int komaPigCheckLanded(TObj *);
extern void func_8011FB1C(TObj *); /* AnimAdvanceWithBox */
extern TObj *FUN_80018448(void); /* ObjAlloc */
extern char MOVE_TABLE_1[], MOVE_TABLE_0[];
extern unsigned char KOMA_PIG_ANIM_BOXES[];
extern unsigned short *D_80133BD4[], *D_80133BD0[], *D_80133BD8[], *D_80133BB8[];

#define SPAWN()                                         \
    if (!(o->b69 & 8)) {                                \
        q = FUN_80018448();                             \
        if (q != 0) {                                   \
            q->active = 1;                              \
            q->type = 0x10;                             \
            q->subtype = 1;                             \
            q->a.p.whole = o->a.p.whole;                \
            q->y.p.whole = o->y.p.whole + 0x10;         \
            q->b.p.whole = o->b.p.whole;                \
        }                                               \
    }

#define FALL(dv)                                        \
    applyFrameVelocityX(o);                                    \
    komaPigCheckWall(o);                                   \
    o->velV += dv;                                      \
    if (o->velV > 0x500) o->velV = 0x500;               \
    o->y.raw += o->velV << 8;

/* The Koma pig falls, bounces and raises dust. */
void komaPigFall(TObj *o)
{
    EX *x = (EX *)((char *)o + 0xb4);
    unsigned char *p;
    unsigned short *a;
    TObj *q;

    switch (o->substep) {
    case 0:
        {
            int t = o->d8c;
            o->b9c = 2;
            x->we = 0;
            x->wc = t;
        }
        o->substep++;
        o->b69 = 0;
        o->velV = 0;
        if (o->movetab == 0) o->movetab = MOVE_TABLE_1;
        break;
    case 1:
        FALL(0x20)
        x->wc += 8;
        if (x->wc < 0x33) break;
        o->substep++;
        o->b69 = 0;
        x->wc = 0xc0;
        o->wac = 0x1e;
        o->anim = a = D_80133BD4[0];
        goto common;
    case 2:
        FALL(0x20)
        x->wc += 5;
        if (x->wc >= 0x100) x->wc = 0x100;
        if (!komaPigCheckLanded(o)) break;
        SPAWN()
        o->b69 = 0;
        x->wc = 0x100;
        o->movetab = MOVE_TABLE_0;
        o->timer = 2;
        o->wac = 0x1d;
        o->substep++;
        o->anim = a = D_80133BD0[0];
        goto common;
    case 3:
        if (--o->timer != -1) break;
        o->timer = 0;
        o->b69 = 0;
        x->wc = 0;
        o->velV = -0x300;
        o->b9c = 1;
        o->wac = 0x1e;
        o->substep++;
        o->anim = a = D_80133BD4[0];
        goto common;
    case 4:
        FALL(0x40)
        if (o->velV <= 0) break;
        o->b9c = 2;
        if (!komaPigCheckLanded(o)) break;
        SPAWN()
        o->timer = 2;
        o->wac = 0x1d;
        o->substep++;
        o->anim = a = D_80133BD0[0];
        goto common;
    case 5:
        if (--o->timer != -1) break;
        o->timer = 0;
        x->wc = 0;
        o->b9c = 1;
        o->velV = -0x200;
        o->b69 = 0;
        o->wac = 0x1e;
        o->substep++;
        o->anim = a = D_80133BD4[0];
        goto common;
    case 6:
        FALL(0x40)
        if (o->timer == 0) {
            x->wc += 2;
            if (x->wc >= 0x16) {
                x->wc = 0xe0;
                o->timer = 1;
                o->wac = 0x1f;
                {
                    unsigned short *b = D_80133BD8[0];
                    unsigned char *r;
                    o->anim = b;
                    r = &KOMA_PIG_ANIM_BOXES[b[1] * 4];
                    o->box0 = *r++;
                    o->box1 = *r++;
                    o->box2 = *r++;
                    o->box3 = *r++;
                    o->animTimer = ((unsigned short *)o->anim)[3] & 0x3fff;
                }
            }
        } else {
            x->wc += 4;
            if (x->wc >= 0x100) x->wc = 0x100;
        }
        if (o->velV <= 0) break;
        o->b9c = 2;
        if (!komaPigCheckLanded(o)) break;
        SPAWN()
        o->b69 = 0;
        x->wc = 0;
        o->timer = 0x14;
        o->wac = 0x17;
        o->substep++;
        o->anim = a = D_80133BB8[0];
    common:
        p = &KOMA_PIG_ANIM_BOXES[a[1] * 4];
        o->box0 = *p++;
        o->box1 = *p++;
        o->box2 = *p++;
        o->box3 = *p++;
        o->animTimer = ((unsigned short *)o->anim)[3] & 0x3fff;
        break;
    case 7:
        func_8011FB1C(o);
        if (--o->timer == -1) {
            o->state = x->ba;
            o->substep = x->bb;
            o->b68 = 0;
        }
        break;
    }
    if (o->animFrame) o->d8c = *(unsigned char *)&x->wc;
    else o->d8c = -x->wc & 0xff;
}
