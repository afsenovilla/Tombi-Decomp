// FUNC 80119034 488 X011
// MATCHING 80119034 488
#include "gv2.h"
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"
typedef struct { char c[12]; } V12;
typedef struct { void **anims; int a; int b; } AT;
extern AT FACTORY_NPC_DEFS_ANIMS[];
extern short DRAW_FROZEN;
extern void AnimLoadDuration(TObj *);
extern int showMessageBoxDirect(int, int, V12 *);

/* The worker of the power plant reminds the player of the elevator. */
void powerPlantElevatorHintTalk(TObj *o)
{
    V12 b;
    TObj *p;

    switch (o->state) {
    case 0:
        if (o->b68) {
            ((unsigned char*)&GVARS.b42)[0] = 1;
            ((unsigned char*)&GV2.bb0)[0] = 2;
            ((unsigned char*)&PLAYER.obj.b04)[0] = 5;
            ((unsigned char*)&PLAYER.obj.step)[0] = 0;
            ((unsigned char*)&PLAYER.obj.state)[0] = 0;
            o->wbc = o->animFrame;
            o->animFrame = o->b68 & 1;
            b = *(V12 *)&o->a;
            o->anim = FACTORY_NPC_DEFS_ANIMS[o->subtype].anims[2];
            AnimLoadDuration(o);
            o->d90 = showMessageBoxDirect(2, 5, &b);
            o->state++;
        }
        break;
    case 1:
        p = (TObj *)o->d90;
        if (p->b04 == 2) {
            p->b04 = 3;
            o->anim = FACTORY_NPC_DEFS_ANIMS[o->subtype].anims[0];
            AnimLoadDuration(o);
            o->state++;
        }
        break;
    case 2:
        ((unsigned char*)&GVARS.b42)[0] = 0;
        ((short*)&PLAYER.obj.wb2)[0] = 0;
        DRAW_FROZEN = 0;
        o->animFrame = o->wbc;
        ((unsigned char*)&PLAYER.obj.b04)[0] = 1;
        ((unsigned char*)&PLAYER.obj.step)[0] = 0;
        ((unsigned char*)&PLAYER.obj.state)[0] = 0;
        o->b68 = 0;
        o->step = 0;
        o->state = 0;
        break;
    }
}
