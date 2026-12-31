// FUNC 80117864 392 X017
// MATCHING 80117864 392
#include "gcd.h"
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"
typedef struct { void **p; int x, y; } AT;
extern signed char GAME_PLAYER_MODE;
extern AT WATERFALL_HINT_NPC_DEFS_ANIMS[];
extern void FUN_8001fe94(TObj *, int); /* AnimJump */
extern void FUN_8001fec0(TObj *); /* AnimAdvance */
extern void FUN_80026e0c(int, int); /* removeItemFromInventory */

/* Scene in which the character walks away to the left, while the player waits. */
void waterfallHintNpcWalkScene(TObj *o)
{
    switch (o->state) {
    case 0:
        GVARS.b42 = 1;
        GVARS.b3f = 1;
        GAME_PLAYER_MODE = 2;
        PLAYER.obj.b04 = 5;
        PLAYER.obj.step = 0;
        PLAYER.obj.state = 0;
        o->anim = WATERFALL_HINT_NPC_DEFS_ANIMS[o->subtype].p[1];
        FUN_8001fe94(o, 0);
        o->animFrame = 1;
        o->timer = 60;
        o->state++;
        break;
    case 1:
        o->h->p.whole -= 2;
        FUN_8001fec0(o);
        if (--o->timer > 0) break;
        FUN_80026e0c(0x3c, 1);
        GCD.bcfd6 = 1;
        PLAYER.obj.b04 = 1;
        PLAYER.obj.step = 0x31;
        PLAYER.obj.state = 0;
        FUN_80026e0c(0x3c, 1);
        o->state++;
        break;
    case 2:
        o->h->p.whole -= 2;
        FUN_8001fec0(o);
        break;
    }
}
