// FUNC 80118974 372 X016
// MATCHING 80118974 372
#include "gcd.h"
#include "TOBJ.H"

typedef struct {
    unsigned char b0, b1, b2, b3;
    unsigned short w4;
    short w6;
    void **anim;
} T80118974;

extern T80118974 JUICE_SELLER_DEFS[];
extern int SPR_DATA[];
extern void AnimLoadDuration(TObj *);

/* Sets up the juice seller. */
void initJuiceSeller(TObj *o)
{
    o->box0 = JUICE_SELLER_DEFS[o->subtype].b0;
    o->box1 = JUICE_SELLER_DEFS[o->subtype].b1;
    o->box2 = JUICE_SELLER_DEFS[o->subtype].b2;
    o->box3 = JUICE_SELLER_DEFS[o->subtype].b3;
    o->w1e = JUICE_SELLER_DEFS[o->subtype].w4;
    o->d3c = SPR_DATA[JUICE_SELLER_DEFS[o->subtype].w6];
    o->anim = JUICE_SELLER_DEFS[o->subtype].anim[(unsigned short)o->wb4];
    AnimLoadDuration(o);
    o->d8c = 0;
    o->b0d = 0;
    o->b0a = 0;
    o->b0f = 0;
    o->step = 0;
    o->category |= 0x80;
    o->b04++;
    if (GCD.bcded == 0xff) o->b04 = 3;
}
