// FUNC 80117224 744 X017
// MATCHING 80117224 744
#include "gcd.h"
#include "gv2.h"
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"
typedef struct { char c[12]; } V12;
typedef struct { void **anims; int a; int b; } AT;
extern AT WATERFALL_HINT_NPC_DEFS_ANIMS[];
extern short DRAW_FROZEN;
extern void FUN_8001fe94(TObj *, int); /* AnimJump */
extern void FUN_8001fec0(TObj *); /* AnimAdvance */
extern int showMessageBoxDirect(int, int, V12 *);
extern void setEventStarted(int, int, int);

/* The character says that the door of the machine room of the Iron Castle does not open. */
void ironCastleMachineRoomTalk(TObj *o)
{
    V12 b;
    TObj *p;

    switch (o->state) {
    case 0:
        if (o->b68) {
            b = *(V12 *)&o->a;
            ((unsigned char*)&GVARS.b42)[0] = 1;
            ((unsigned char*)&GV2.bb0)[0] = 2;
            ((unsigned char*)&PLAYER.obj.b04)[0] = 5;
            ((unsigned char*)&PLAYER.obj.step)[0] = 0;
            ((unsigned char*)&PLAYER.obj.state)[0] = 0;
            o->wbc = o->animFrame;
            o->animFrame = o->b68 & 1;
            o->anim = WATERFALL_HINT_NPC_DEFS_ANIMS[o->subtype].anims[2];
            FUN_8001fe94(o, 0);
            o->d90 = showMessageBoxDirect(2, 0x2c, &b);
            o->state++;
        } else if (GVARS.useItemPending) {
            if (GVARS.useItemId == 0x3c && ((unsigned char*)&GCD.bce0a)[0] == 1) {
                o->step = 3;
                o->state = 0;
            }
            GVARS.useItemPending = 0;
        }
        break;
    case 1:
        FUN_8001fec0(o);
        p = (TObj *)o->d90;
        if (p->b04 == 2) {
            p->b04 = 3;
            o->anim = WATERFALL_HINT_NPC_DEFS_ANIMS[o->subtype].anims[0];
            FUN_8001fe94(o, 0);
            ((unsigned char*)&GVARS.b42)[0] = 0;
            ((short*)&PLAYER.obj.wb2)[0] = 0;
            o->timer = 4;
            DRAW_FROZEN = 0;
            if (((unsigned char*)&GCD.bce0a)[0] == 0) {
                setEventStarted(0x66, 1, 1);
                o->timer = 0xc8;
            }
            o->state = 2;
        }
        break;
    case 2:
        FUN_8001fec0(o);
        if (--o->timer) o->state = 9;
        break;
    case 9:
        ((unsigned char*)&GVARS.b42)[0] = 0;
        ((short*)&PLAYER.obj.wb2)[0] = 0;
        DRAW_FROZEN = 0;
        o->animFrame = o->wbc;
        o->anim = WATERFALL_HINT_NPC_DEFS_ANIMS[o->subtype].anims[0];
        FUN_8001fe94(o, 0);
        ((unsigned char*)&PLAYER.obj.b04)[0] = 1;
        ((unsigned char*)&PLAYER.obj.step)[0] = 0;
        ((unsigned char*)&PLAYER.obj.state)[0] = 0;
        o->b68 = 0;
        o->step = 0;
        o->state = 0;
        break;
    }
}
