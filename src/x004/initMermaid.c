// FUNC 801293a0 388 X004
// MATCHING 801293a0 388
#include "gcd.h"
#include "player.h"
#include "TOBJ.H"
typedef struct {
    unsigned char b0, b1, b2, b3;
    unsigned short w1e;
    short idx;
    void **tab;
} Ent;
extern Ent MERMAID_DEFS[];
extern int SPR_DATA[];
extern void FUN_8001fe6c(TObj *); /* AnimLoadDuration */

/* Sets up the mermaid, once her event is open. */
void initMermaid(TObj *o)
{
    if (GCD.bce22) {
        o->box0 = MERMAID_DEFS[o->subtype].b0;
        o->box1 = MERMAID_DEFS[o->subtype].b1;
        o->box2 = MERMAID_DEFS[o->subtype].b2;
        o->box3 = MERMAID_DEFS[o->subtype].b3;
        o->w1e = MERMAID_DEFS[o->subtype].w1e;
        o->d3c = SPR_DATA[MERMAID_DEFS[o->subtype].idx];
        o->anim = *MERMAID_DEFS[o->subtype].tab;
        FUN_8001fe6c(o);
        o->b0d = 1;
        o->w08 = 0x7809;
        o->d8c = 0;
        o->b0a = 2;
        o->b68 = 0;
        o->category |= 0x80;
        o->b0f = ((unsigned char*)&PLAYER.obj.b0f)[0] + 5;
    }
    o->b04++;
}
