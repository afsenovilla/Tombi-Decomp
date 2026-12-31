// FUNC 8011d9a4 316 X004
// MATCHING 8011d9a4 316
#include "gvars.h"
#include "TOBJ.H"
extern unsigned char D_801152E8[];
extern void PlayerSetAnimIfChanged(TObj *, int);
extern void SfxPlay2(int, int);
extern void AnimAdvance(TObj *);
extern void playerSetAngleFromSlope(TObj *);

#define B(o, n) (((unsigned char *)(o))[n])

/* Player step: the player is dizzy and cannot move for some seconds. */
void playerStepDizzy(TObj *o)
{
    switch (o->state) {
    case 0:
        ((unsigned char*)&GVARS.b3f)[0] = 1;
        o->wb2 = 0;
        B(o, 0xa2) = 1;
        PlayerSetAnimIfChanged(o, 0x41);
        SfxPlay2(0x25, 0x28);
        B(o, 0xab) = 2;
        o->timer = 0x78;
        o->state++;
        break;
    case 1:
        AnimAdvance(o);
        if (--o->timer > 0) break;
        o->timer = 0x3c;
        o->state++;
        break;
    case 2:
        playerSetAngleFromSlope(o);
        AnimAdvance(o);
        if (--o->timer > 0) break;
        ((unsigned char*)&GVARS.b3f)[0] = 0;
        o->d8c = D_801152E8[o->wb0];
        o->b04 = 1;
        o->wb2 = 0;
        B(o, 0xac) = 0;
        B(o, 0xab) = 0;
        o->step = 0x20;
        o->state = 0;
        break;
    }
}
