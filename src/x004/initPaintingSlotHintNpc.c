// FUNC 80129fc8 348 X004
// MATCHING 80129fc8 348
#include "TOBJ.H"

typedef struct {
    unsigned char b0, b1, b2, b3;
    unsigned short w4;
    short w6;
    void **anim;
} T80129FC8;

extern T80129FC8 PAINTING_SLOT_HINT_NPC_DEFS[];
extern int SPR_DATA[];

extern void AnimLoadDuration(TObj *);

/* Sets up the character who talks about the painting. */
void initPaintingSlotHintNpc(TObj *o)
{
    o->box0 = PAINTING_SLOT_HINT_NPC_DEFS[o->subtype].b0;
    o->box1 = PAINTING_SLOT_HINT_NPC_DEFS[o->subtype].b1;
    o->box2 = PAINTING_SLOT_HINT_NPC_DEFS[o->subtype].b2;
    o->box3 = PAINTING_SLOT_HINT_NPC_DEFS[o->subtype].b3;
    o->w1e = PAINTING_SLOT_HINT_NPC_DEFS[o->subtype].w4;
    o->d3c = SPR_DATA[PAINTING_SLOT_HINT_NPC_DEFS[o->subtype].w6];
    o->anim = PAINTING_SLOT_HINT_NPC_DEFS[o->subtype].anim[o->b6b];
    AnimLoadDuration(o);
    o->b0a = 2;
    o->d8c = 0;
    o->b0d = 0;
    o->b68 = 0;
    o->category |= 0x80;
    o->b04++;
}
