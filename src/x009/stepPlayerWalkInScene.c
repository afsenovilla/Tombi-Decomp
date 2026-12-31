// FUNC 80129914 440 X009
// MATCHING 80129914 440
#include "gvars.h"
#include "TOBJ.H"

extern TObj PLAYER;
extern void playerSetAnimIfChangedAt(TObj *, int, int);

/* Scene in which the player walks into the background by themselves. The exact place is not certain. */
void stepPlayerWalkInScene(TObj *o)
{
    switch (o->step) {
    case 0:
        ((unsigned char*)&GVARS.b42)[0] = 1;
        ((unsigned char*)&GVARS.b3f)[0] = 1;
        PLAYER.animFrame = 1;
        PLAYER.b04 = 5;
        PLAYER.step = 0;
        PLAYER.state = 0;
        PLAYER.visible = 1;
        playerSetAnimIfChangedAt(&PLAYER, 2, 0);
        PLAYER.b69 = 0;
        *(signed char *)&PLAYER.b0f = -8;
        o->step++;
    case 1:
        if (PLAYER.b69) {
            PLAYER.b04 = 5;
            PLAYER.step = 100;
            PLAYER.state = 0;
            PLAYER.y.p.whole = -0x1d0;
            playerSetAnimIfChangedAt(&PLAYER, 2, 0);
            o->step++;
        }
        break;
    case 2:
        PLAYER.h->raw -= 0x10000;
        if (PLAYER.h->p.whole < 0x1068) {
            PLAYER.h->p.whole = 0x1068;
            playerSetAnimIfChangedAt(&PLAYER, 0x2c, 0);
            o->step++;
        }
        break;
    case 3:
        PLAYER.d->raw -= 0x10000;
        break;
    }
}
