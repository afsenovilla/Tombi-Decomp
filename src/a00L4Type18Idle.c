// FUNC 8011f79c 580 X000
// MATCHING 8011f79c 580
#include "TOBJ.H"
#define SUB(o) ((TObj *)(o)->d90)
extern void *A00_L4_TYPE18_ANIMS;
extern void *DAT_8013b150;
extern unsigned short PLAYER_STATE;
extern unsigned char DAT_800a60a1;
extern unsigned char DAT_800a60a3;
extern void AnimLoadDuration(TObj *);
extern int MulNegSinScaled(int, int);
extern void AnimAdvance(TObj *);

/* Step of the area 0 object of layer 4 type 0x18: floats in place until the player gets on. */
void a00L4Type18Idle(TObj *o)
{
    int t;
    TObj *p;
    switch (o->state) {
    case 0:
        o->b69 = 0;
        o->anim = A00_L4_TYPE18_ANIMS;
        AnimLoadDuration(o);
        p = SUB(o);
        o->d88 = 0x100;
        o->velX = o->y.p.whole;
        o->velY = o->y.p.whole;
        p->h->p.whole = o->h->p.whole - 6;
        o->state++;
    case 1:
        o->d88 += 4;
        o->y.p.whole = o->velX + MulNegSinScaled((unsigned char)o->d88, 4);
        AnimAdvance(SUB(o));
        AnimAdvance(o);
        if (PLAYER_STATE == 5 && DAT_800a60a1 && DAT_800a60a3) {
            o->state = 2;
            o->timer = 0x28;
        }
        break;
    case 2:
        o->d88 += 4;
        o->y.p.whole = o->velX + MulNegSinScaled((unsigned char)o->d88, 4);
        AnimAdvance(o);
        AnimAdvance(SUB(o));
        if (o->b69) {
            p = SUB(o);
            p->anim = DAT_8013b150;
            AnimLoadDuration(p);
            DAT_800a60a3 = 0;
            o->step = 1;
            o->state = 0;
        }
        break;
    case 3:
        AnimAdvance(o);
        o->d88 += 4;
        if (o->d88 > 0x200)
            o->d88 = 0x200;
        t = MulNegSinScaled((unsigned char)o->d88, 4);
        if ((short)t < 0)
            t = -t;
        o->y.p.whole = o->velX + t;
        o->velX++;
        if (o->velX < o->velY) {
            o->velX = o->velY;
            o->state = 2;
            o->velY = o->y.p.whole + 0x10;
        }
        break;
    }
}
