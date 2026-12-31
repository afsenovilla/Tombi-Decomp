// FUNC 80129430 384 X003
// MATCHING 80129430 384
#include "gcd.h"
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"

typedef struct { int *p; int pad[2]; } E12;
extern E12 PHOENIX_SPIRIT_HINT_NPC_DEFS_ANIMS[];
void AnimLoadDuration(TObj *o);
void AnimAdvance(TObj *o);
short MulNegSinScaled(int a, int b);

/* A character of the third group flies off to the right. */
void phoenixSpiritHintLeaveC(TObj *o)
{
    switch (o->state) {
    case 0:
        o->animFrame = 0;
        o->velX = 0x80;
        o->velY = -0x10;
        o->d34 = o->y.raw;
        ((unsigned char*)&GVARS.b39)[0] = 1;
        o->anim = (void *)PHOENIX_SPIRIT_HINT_NPC_DEFS_ANIMS[o->subtype].p[5];
        AnimLoadDuration(o);
        o->state++;
    case 1:
        AnimAdvance(o);
        o->h->raw += o->velX << 8;
        o->d84 = (o->d84 + 4) & 0xfff;
        o->y.raw = o->d34 + (MulNegSinScaled(*(short *)&o->d8c, 0x40) << 16);
        o->d34 += o->velY << 8;
        o->velY -= 0x10;
        if (o->velY < -0x180) {
            o->velY = -0x180;
        }
        (*(unsigned short **)&PLAYER.obj.h)[1] = o->h->p.whole;
        PLAYER.obj.y.p.whole = o->y.p.whole - 0x10;
        if (o->visible == 0) {
            GCD.bcdc7 = 2;
            o->b04 = 3;
        }
        break;
    }
}
