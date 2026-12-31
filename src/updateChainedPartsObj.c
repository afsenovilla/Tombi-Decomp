// FUNC 8011dd30 340 X000
// MATCHING 8011dd30 340
// probably: chained three-part object (subtype 0..2 via chainedPartsBendSub0/D670/D300): places the child d94 on the angle animFrame at radius ba5, table at 80138B84
#include "TOBJ.H"
extern short DAT_8007a1f0[];
extern short COS_TABLE[];
extern void chainedPartsBendSub0(TObj *);
extern void chainedPartsBendSub1(TObj *);
extern void chainedPartsBendSub2(TObj *);

/* Handler of an object made of three linked parts that bends under the player. */
void updateChainedPartsObj(TObj *o)
{
    int dy, dx;
    TObj *p;
    o->d8c = (0x80 - o->animFrame) << 4;
    dy = (signed char)o->ba5 * DAT_8007a1f0[o->animFrame] << 4;
    dx = (signed char)o->ba5 * COS_TABLE[o->animFrame] << 4;
    p = (TObj *)o->d94;
    p->y.raw = o->y.raw + dy + (o->velY << 16);
    o->d34 = p->y.p.whole;
    p->a.raw = o->a.raw + dx;
    o->d30 = p->a.p.whole;
    o->box1 = (dx < 0 ? -dx >> 16 : dx >> 16);
    o->box0 = o->box1 = o->box1;
    o->box3 = o->velX + ((dy < 0 ? -dy >> 16 : dy >> 16));
    switch (o->subtype) {
    case 0:
        chainedPartsBendSub0(o);
        break;
    case 1:
        chainedPartsBendSub1(o);
        break;
    case 2:
        chainedPartsBendSub2(o);
        break;
    }
}
