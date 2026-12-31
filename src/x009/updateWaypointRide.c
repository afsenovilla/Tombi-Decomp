// FUNC 8011a4a8 504 X009
// MATCHING 8011a4a8 504
#include "spad.h"
#include "gcd.h"
#include "gv2.h"
#include "TOBJ.H"
#include "gamestate.h"
extern TObj PLAYER;
extern unsigned long *D_8012B1A0, *D_8012B1B4;
extern unsigned long *D_8012B190[];
extern char D_8012B0F0[];
extern char D_8012B110[];
extern char D_8012B130[];
extern char D_8012B150[];
static unsigned *D_8012B1A4[4] = {
    (unsigned *)D_8012B0F0, (unsigned *)D_8012B110, (unsigned *)D_8012B130, (unsigned *)D_8012B150,
};
extern void *D_8013105C;
extern void loadImageRect(unsigned long *, short, short, short, short);
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern void waypointRideStep(TObj *);
extern void FUN_80018ca4(TObj *); /* ObjListPush_1F800220 */
extern void FUN_800187e4(TObj *); /* ObjFree */

/* Handler of the ride that carries the hidden player along a path in the air. */
void updateWaypointRide(TObj *o)
{
    switch (o->b04) {
    case 0:
        PLAYER.active = 5;
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        o->b0a = 0;
        o->b0f = 0;
        o->animFrame = 0;
        *(int *)&o->w5c = o->a.p.whole;
        o->d60 = o->y.p.whole;
        o->d64 = o->b.p.whole;
        if (((unsigned char*)&GCD.bcf06)[0]) {
            loadImageRect(D_8012B1A0, 0x90, 0x1f0, 0x10, 1);
            loadImageRect(D_8012B1B4, 0x90, 0x1f1, 0x10, 1);
        } else if (((unsigned char*)&GCD.bd006)[0]) {
            loadImageRect(D_8012B1A0, 0x90, 0x1f0, 0x10, 1);
            loadImageRect(D_8012B1B4, 0x90, 0x1f1, 0x10, 1);
        } else {
            loadImageRect(D_8012B190[GAME.displayExpBar], 0x90, 0x1f0, 0x10, 1);
            loadImageRect(D_8012B1A4[GV2.bb3], 0x90, 0x1f1, 0x10, 1);
        }
        o->w1e = 1;
        o->b0d = 0x80;
        o->b04++;
        o->d3c = ((int*)&SPAD.i2e0)[0];
        o->anim = D_8013105C;
        AnimLoadDuration(o);
        break;
    case 1:
        waypointRideStep(o);
        AnimAdvance(o);
        o->visible = 1;
        FUN_80018ca4(o);
        break;
    case 2:
    case 3:
        FUN_800187e4(o);
        break;
    }
}
