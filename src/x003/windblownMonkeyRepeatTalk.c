// FUNC 8012cc10 432 X003
// MATCHING 8012cc10 432
// VERSION SLPS_01144 x03 8012BDF0 468
#if defined(VERSION_SLPS_01144)
#include "gcd.h"
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"
typedef struct { char c[12]; } B12;

extern void *D_801399CC[], *D_801399BC[];
extern TObj *showMessageBoxDirect(int, int, B12 *);
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);

/* The monkey tells again about the wind and the trousers. */
void func_8012BDF0(TObj *o)
{
    B12 v;
    TObj *p;

    v = *(B12 *)&o->a;
    switch (o->state) {
    case 0:
        o->animFrame = 1;
        o->b68 = 0;
        o->wac = 9;
        o->state++;
        o->anim = D_801399CC[0];
        AnimLoadDuration(o);
        break;
    case 1:
        AnimAdvance(o);
        if (o->b68 == 0)
            break;
        ((unsigned char*)&PLAYER.obj.b04)[0] = 5;
        ((unsigned char*)&GVARS.b3f)[0] = 1;
        ((unsigned char*)&GVARS.b42)[0] = 1;
        ((unsigned char*)&PLAYER.obj.step)[0] = 0;
        ((unsigned char*)&PLAYER.obj.state)[0] = 0;
        o->wac = 5;
        o->state++;
        o->animFrame = o->b68 & 1;
        o->anim = D_801399BC[0];
        AnimLoadDuration(o);
        ((unsigned char*)&GCD.bcf03)[0] = 2;
        o->d90 = (int)showMessageBoxDirect(6, 5, &v);
        break;
    case 2:
        AnimAdvance(o);
        p = (TObj *)o->d90;
        if (p->b04 != 2)
            break;
        p->b04 = 3;
        ((unsigned char*)&PLAYER.obj.b04)[0] = 1;
        ((unsigned char*)&GVARS.b3f)[0] = 0;
        ((unsigned char*)&GVARS.b42)[0] = 0;
        ((unsigned char*)&PLAYER.obj.step)[0] = 0;
        ((unsigned char*)&PLAYER.obj.state)[0] = 0;
        o->step = 2;
        o->state = 0;
        break;
    }
}
#else
#include "gcd.h"
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"
typedef struct { char c[12]; } B12;

extern void *D_801399CC[], *D_801399BC[];
extern TObj *showMessageBoxDirect(int, int, B12 *);
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);

/* The monkey tells again about the wind and the trousers. */
void windblownMonkeyRepeatTalk(TObj *o)
{
    B12 v;
    TObj *p;

    v = *(B12 *)&o->a;
    switch (o->state) {
    case 0:
        o->animFrame = 1;
        o->b68 = 0;
        o->wac = 9;
        o->state++;
        o->anim = D_801399CC[0];
        AnimLoadDuration(o);
        break;
    case 1:
        AnimAdvance(o);
        if (o->b68 == 0)
            break;
        ((unsigned char*)&PLAYER.obj.b04)[0] = 5;
        ((unsigned char*)&GVARS.b3f)[0] = 1;
        ((unsigned char*)&GVARS.b42)[0] = 1;
        ((unsigned char*)&PLAYER.obj.step)[0] = 0;
        ((unsigned char*)&PLAYER.obj.state)[0] = 0;
        o->wac = 5;
        o->state++;
        o->animFrame = o->b68 & 1;
        o->anim = D_801399BC[0];
        AnimLoadDuration(o);
        ((unsigned char*)&GCD.bcf03)[0] = 2;
        o->d90 = (int)showMessageBoxDirect(6, 5, &v);
        break;
    case 2:
        AnimAdvance(o);
        p = (TObj *)o->d90;
        if (p->b04 != 2)
            break;
        p->b04 = 3;
        o->step = 2;
        o->state = 1;
        o->b68 = 1;
        break;
    }
}
#endif
