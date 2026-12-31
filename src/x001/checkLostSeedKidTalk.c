// FUNC 80139b2c 292 X001
// MATCHING 80139b2c 292
#include "gcd.h"
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"
#include "gamestate.h"

extern unsigned char D_800A60F8;
extern signed char GAME_PLAYER_MODE;
extern unsigned short JOYPAD_STATE, BUTTON_MASK_A;

/* Checks if the conversation with the child who looks for flower seeds should start. */
int checkLostSeedKidTalk(TObj *o)
{
    TObj *p = *(TObj **)&o->category;
    int r = 0;

    if (GCD.bcdb2 >= 2) return 0;
    if (!(GAME.area00_eventControl & 0x100) && PLAYER.obj.b04 == 1 && PLAYER.obj.b69 &&
        (unsigned short)((*(unsigned short*)&PLAYER.obj.y.p.whole) + 0x50a) < 0x10 &&
        (unsigned short)((*(Fix16 **)&PLAYER.obj.h)->p.whole - p->h->p.whole + 0x30) < 0x60) {
        if (*(unsigned short *)&o->anim) {
            r = 1;
        } else if (GAME_PLAYER_MODE == PLAYER.obj.b04 && (JOYPAD_STATE & BUTTON_MASK_A)) {
            r = 1;
            *(unsigned short *)&o->anim = 1;
            GVARS.b42 = 1;
            D_800A60F8 = 1;
        }
    }
    return r;
}
