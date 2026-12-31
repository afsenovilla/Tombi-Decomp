// FUNC 8011a1b4 376 X018
// MATCHING 8011a1b4 376
#include "player.h"
#include "TOBJ.H"

typedef struct {
    unsigned char b0, b1, b2, b3;
    unsigned short w4;
    short w6;
    void **anim;
} T8011A1B4;

extern T8011A1B4 WITCH_MIZUNO_DEFS[];
extern int SPR_DATA[];
extern void AnimLoadDuration(TObj *);

/* Sets up the Witch Mizuno. */
void initWitchMizuno(TObj *o)
{
    o->box0 = WITCH_MIZUNO_DEFS[o->subtype].b0;
    o->box1 = WITCH_MIZUNO_DEFS[o->subtype].b1;
    o->box2 = WITCH_MIZUNO_DEFS[o->subtype].b2;
    o->box3 = WITCH_MIZUNO_DEFS[o->subtype].b3;
    o->w1e = WITCH_MIZUNO_DEFS[o->subtype].w4;
    o->d3c = SPR_DATA[WITCH_MIZUNO_DEFS[o->subtype].w6];
    o->anim = WITCH_MIZUNO_DEFS[o->subtype].anim[(unsigned short)o->wb4];
    AnimLoadDuration(o);
    o->b0d = 1;
    o->w08 = 0x780c;
    o->b0a = 2;
    o->d8c = 0;
    o->b68 = 0;
    o->category |= 0x80;
    o->b0f = PLAYER.obj.b0f + 1;
    o->b04++;
}
