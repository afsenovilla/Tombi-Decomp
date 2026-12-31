// FUNC 8011db10 332 X014
// MATCHING 8011db10 332
#include "spad.h"
#include "TOBJ.H"
#include "gamestate.h"
typedef struct { char p[4]; unsigned short t; char q[2]; } E8;
typedef struct {
    TObj o;
    char pc0[6];
    short wc6;
} T2;
extern unsigned short PLAYER_H_WHOLE[];
extern unsigned char D_80125D80[];
extern void AnimAdvance(T2 *);
extern int Rand(void);

/* Checks if the condition to go on is met. */
static __inline__ int check(T2 *o)
{
    if (GAME.selectedSection != 7) return 0;
    o->wc6 = 0;
    if ((unsigned short)(o->o.h->p.whole - PLAYER_H_WHOLE[0] + 0x40) > 0x80) return 0;
    if ((unsigned short)(o->o.y.p.whole - (*(unsigned short*)((char*)&SPAD.i16c + 2)) + 0x40) > 0x80) return 0;
    if (D_80125D80[Rand() & 0xf]) o->wc6 = 1;
    else o->wc6 = 2;
    return 1;
}

/* The Evil Pig waits for a time given by the point where it is. */
void evilPigBossWait(T2 *o)
{
    E8 *t;

    AnimAdvance(o);
    switch (o->o.state) {
    case 0:
        o->o.d8c = 0;
        t = (E8 *)o->o.d94;
        t += o->o.wae;
        o->o.timer = t->t;
        o->o.state++;
    case 1:
        if (--o->o.timer == -1) {
            o->o.step = 0;
            o->o.state = 0;
            o->o.substep = 0;
        }
        if (check(o)) {
            o->o.step = 1;
            o->o.state = 0;
            o->o.substep = 0;
        }
        break;
    }
}
