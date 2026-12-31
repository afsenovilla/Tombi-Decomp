// FUNC 8012c97c 660 X003
// MATCHING 8012c97c 660
#include "gcd.h"
#include "gv2.h"
#include "gvars.h"
#include "TOBJ.H"

extern TObj PLAYER;
extern unsigned char PLAYER_STATE, PLAYER_SUBSTATE, PLAYER_STEP;
extern void *D_801399D8[], *D_801399D4[];
extern int AnimAdvance(TObj *o);
extern void AnimLoadDuration(TObj *o);
extern short TileCollideAt(TObj *o, short x, short y);

/* Checks if there is ground under either side of the object. */
static __inline__ int hit(TObj *o)
{
    if (TileCollideAt(o, o->h->p.whole + 8, o->y.p.whole + 0x10)) return 1;
    return TileCollideAt(o, o->h->p.whole - 8, o->y.p.whole + 0x10) != 0;
}

/* The monkey hangs in its place until the player frees it. */
void windblownMonkeyIdle(TObj *o)
{
    int k;
    switch (o->state) {
    case 0:
        if (GV2.bc3 & 2) {
            o->step = 4;
            o->a.p.whole = 0x842;
            o->y.p.whole = -0x38e;
            break;
        }
        o->b6a = 0;
        o->active = 1;
        o->state++;
    case 1:
        AnimAdvance(o);
        if (o->b6a) {
            GCD.bcf03 = k = 1;
            o->timer = 1;
            o->b69 = 0;
            o->velV = 0;
            o->wac = 0xc;
            o->state++;
            o->anim = D_801399D8[0];
            AnimLoadDuration(o);
            PLAYER_STATE = 5;
            PLAYER_SUBSTATE = 0;
            PLAYER_STEP = 0;
            GVARS.b3f = k;
            GVARS.b42 = k;
        }
        break;
    case 2:
        AnimAdvance(o);
        o->a.raw += 0x14000;
        PLAYER.a.raw += 0x14000;
        o->velV += 0x20;
        if (o->velV > 0x500) o->velV = 0x500;
        o->y.raw += o->velV << 8;
        if (hit(o)) {
            o->timer = 10;
            o->b69 = 0;
            o->wac = 0xb;
            o->state++;
            o->anim = D_801399D4[0];
            AnimLoadDuration(o);
        }
        break;
    case 3:
        AnimAdvance(o);
        if (--o->timer == 0) {
            o->state = 0;
            o->step++;
        }
        break;
    }
}
