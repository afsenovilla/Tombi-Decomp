// FUNC 8012078c 752 X004
// MATCHING 8012078c 752
#include "TOBJ.H"
typedef struct { unsigned char b0, b1; char p2[8]; unsigned char b0a, b0b; short w0c; short w0e; } X;
extern char MOVE_TABLE_0[];
extern unsigned char KOMA_PIG_ANIM_BOXES[];
extern unsigned short *D_80133BB4[];
extern char D_801344F8[];
extern char D_80134508[];
extern char D_80134520[];
extern char D_80134530[];
static unsigned *D_80133BB8[6] = {
    (unsigned *)D_801344F8, (unsigned *)D_80134508, (unsigned *)D_80134520, (unsigned *)D_80134530,
    (unsigned *)D_80134530, (unsigned *)D_80134530,
};
extern TObj *ObjAlloc(void);
extern void applyFrameVelocityX(TObj *);
extern int komaPigCheckLanded(TObj *);
extern int komaPigCheckWall(TObj *);
extern int AnimAdvanceWithBox(TObj *);

/* Sets the collision box for an animation, from its table. */
static __inline__ void SETBOX(TObj *o, int idx)
{
    unsigned char *b = KOMA_PIG_ANIM_BOXES + idx * 4;
    o->box0 = *b++;
    o->box1 = *b++;
    o->box2 = *b;
    o->box3 = b[1];
}

/* The Koma pig jumps. */
void komaPigJump(TObj *o)
{
    X *x = (X *)((char *)o + 0xb4);
    unsigned short *a;
    TObj *e;

    switch (o->substep) {
    case 0:
        o->b9d = 0;
        o->substep++;
    case 1:
        x->w0c = o->d8c;
        x->w0e = 0;
        o->movetab = MOVE_TABLE_0;
        o->velV = -0x280;
        o->b9c = 1;
        o->b69 = 0;
        o->wac = 0x16;
        o->substep++;
        a = D_80133BB4[0];
        o->anim = a;
        SETBOX(o, a[1]);
        o->animTimer = ((unsigned short *)o->anim)[3] & 0x3fff;
        break;
    case 2:
        applyFrameVelocityX(o);
        komaPigCheckWall(o);
        AnimAdvanceWithBox(o);
        o->velV += 0x20;
        o->y.raw += o->velV << 8;
        if (o->velV > 0) o->b9c = 2;
        o->b69 = 0;
        o->timer = 0;
        o->substep++;
        break;
    case 3:
        if (o->velV < 0x400) {
            applyFrameVelocityX(o);
            komaPigCheckWall(o);
        }
        AnimAdvanceWithBox(o);
        o->velV += 0x20;
        if (o->velV > 0x500) o->velV = 0x500;
        o->y.raw += o->velV << 8;
        if (komaPigCheckLanded(o)) {
            if (!(o->b69 & 8)) {
                e = ObjAlloc();
                if (e) {
                    e->active = 1;
                    e->type = 0x10;
                    e->subtype = 1;
                    e->a.p.whole = o->a.p.whole;
                    e->y.p.whole = o->y.p.whole + 0x10;
                    e->b.p.whole = o->b.p.whole;
                }
            }
            o->substep++;
        } else if (o->timer++ > 0x34) {
            o->state = 7;
            o->substep = 1;
        }
        break;
    case 4:
        o->timer = 0x1e;
        o->wac = 0x17;
        o->substep++;
        a = D_80133BB8[0];
        o->anim = a;
        SETBOX(o, a[1]);
        o->animTimer = ((unsigned short *)o->anim)[3] & 0x3fff;
        break;
    case 5:
        AnimAdvanceWithBox(o);
        if (--o->timer == -1) {
            o->state = x->b0a;
            o->substep = x->b0b;
            o->b68 = 0;
        }
        break;
    }
}
