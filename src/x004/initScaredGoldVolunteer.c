// FUNC 80129914 392 X004
// MATCHING 80129914 392
#include "gcd.h"
#include "TOBJ.H"

typedef struct {
    unsigned char b0, b1, b2, b3;
    unsigned short w4;
    short w6;
    void **anim;
} T80129914;

extern T80129914 SCARED_GOLD_VOLUNTEER_DEFS[];
extern int SPR_DATA[];
extern short FUN_8005e420(int, int); /* GetClut */
extern void AnimLoadDuration(TObj *);

/* Sets up the character who is scared of the Evil Pigs but wants to go. */
void initScaredGoldVolunteer(TObj *o)
{
    o->box0 = SCARED_GOLD_VOLUNTEER_DEFS[o->subtype].b0;
    o->box1 = SCARED_GOLD_VOLUNTEER_DEFS[o->subtype].b1;
    o->box2 = SCARED_GOLD_VOLUNTEER_DEFS[o->subtype].b2;
    o->box3 = SCARED_GOLD_VOLUNTEER_DEFS[o->subtype].b3;
    o->w1e = SCARED_GOLD_VOLUNTEER_DEFS[o->subtype].w4;
    o->d3c = SPR_DATA[SCARED_GOLD_VOLUNTEER_DEFS[o->subtype].w6];
    o->anim = SCARED_GOLD_VOLUNTEER_DEFS[o->subtype].anim[(unsigned short)o->wb4];
    AnimLoadDuration(o);
    o->d8c = 0;
    o->b0d = 1;
    o->w08 = FUN_8005e420(0x120, 0x1e0);
    o->b0a = 0;
    o->b0f = 0;
    o->step = 0;
    o->category |= 0x80;
    o->b04++;
    if (GCD.bce41 != 1) o->b04 = 3;
}
