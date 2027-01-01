// FUNC 8011b8e0 556 X009
// MATCHING 8011b8e0 556
#include "spad.h"
#include "TOBJ.H"
extern void *D_8012DB6C[];
extern void *D_8012DB74[];
extern short GetClut(int, int);
extern int MulNegSin(int, int);
extern int MulCosDup(int, int);
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern int ObjCullRegister(TObj *);
extern void ObjFreeDup(TObj *);

/* Handler of the chandelier of the dining room (room 9:2), which swings like a pendulum: its chain (subtype 0)
 * and the lamp, on which the player can stand (subtype 1). */
void updateSwingingChandelier(TObj *o)
{
    TObj *e;
    int r;

    switch (o->b04) {
    case 0:
        o->b04++;
        o->step = 0;
        o->state = 0;
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        o->w1e = 6;
        o->b0a = 2;
        o->b0d = 1;
        o->b69 = 0;
        o->w08 = GetClut(0x80, 0x1ff);
        switch (o->subtype & 1) {
        case 0:
            o->anim = D_8012DB6C[o->b0c];
            o->active = 2;
            break;
        case 1:
            o->anim = D_8012DB74[o->b0c];
            o->box0 = 0x20;
            o->box1 = 0x40;
            o->box2 = 0;
            o->box3 = 0x20;
            o->active = 1;
            break;
        }
        o->d3c = SPAD.i2d4;
        AnimLoadDuration(o);
        break;
    case 1:
        switch (o->subtype & 1) {
        case 0:
            o->velX += 2;
            o->velH = MulNegSin(o->velX & 0xff, 0x1000);
            o->d8c = (o->velH >> 8) & 0xfff;
            break;
        case 1:
            e = (TObj *)o->d90;
            o->h->p.whole = e->h->p.whole - MulNegSin(*(unsigned char *)&e->d8c, 0x4c);
            o->y.p.whole = e->y.p.whole + MulCosDup(*(unsigned char *)&e->d8c, 0x4c);
            o->d8c = e->d8c;
            break;
        }
        AnimAdvance(o);
        ObjCullRegister(o);
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        ObjFreeDup(o);
        break;
    }
}
