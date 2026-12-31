// FUNC 80116f7c 376 X018
// MATCHING 80116f7c 376
#include "gcd.h"
#include "TOBJ.H"

typedef struct {
    unsigned char b0, b1, b2, b3;
    unsigned short w4;
    short w6;
    void **anim;
} T80116F7C;

extern T80116F7C JUICE_MAN_DEFS[];
extern int SPR_DATA[];
extern void AnimLoadDuration(TObj *);

/* Sets up the juice man who offers to fight with the player. */
void initJuiceManJoinFight(TObj *o)
{
    o->box0 = JUICE_MAN_DEFS[o->subtype].b0;
    o->box1 = JUICE_MAN_DEFS[o->subtype].b1;
    o->box2 = JUICE_MAN_DEFS[o->subtype].b2;
    o->box3 = JUICE_MAN_DEFS[o->subtype].b3;
    o->w1e = JUICE_MAN_DEFS[o->subtype].w4;
    o->d3c = SPR_DATA[JUICE_MAN_DEFS[o->subtype].w6];
    o->anim = JUICE_MAN_DEFS[o->subtype].anim[(unsigned short)o->wb4];
    AnimLoadDuration(o);
    *(signed char *)&o->b0f = -4;
    o->d8c = 0;
    o->b0d = 0;
    o->b0a = 0;
    o->step = 0;
    o->category |= 0x80;
    o->b04++;
    if (GCD.bcded != 0xff) o->b04 = 3;
}
