// FUNC 80118be0 488 X011
// MATCHING 80118be0 488
#include "gv2.h"
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"
typedef struct { short v[6]; } V6;
typedef struct { void **anims; int a; int b; } AT;
extern AT FACTORY_NPC_DEFS_ANIMS[];
extern short DRAW_FROZEN;
extern void AnimLoadDuration(TObj *);
extern int showMessageBoxDirect(int, int, V6 *);

/* The boss of the factory asks if the player could blow up the door. */
void factoryBossDoorAskTalk(TObj *o)
{
    V6 v;
    TObj *p;

    switch (o->state) {
    case 0:
        if (o->b68 == 0) break;
        ((unsigned char*)&GVARS.b42)[0] = 1;
        ((unsigned char*)&GV2.bb0)[0] = 2;
        ((unsigned char*)&PLAYER.obj.b04)[0] = 5;
        ((unsigned char*)&PLAYER.obj.step)[0] = 0;
        ((unsigned char*)&PLAYER.obj.state)[0] = 0;
        o->wbc = o->animFrame;
        o->animFrame = o->b68 & 1;
        v = *(V6 *)&o->a;
        o->anim = FACTORY_NPC_DEFS_ANIMS[o->subtype].anims[2];
        AnimLoadDuration(o);
        o->d90 = showMessageBoxDirect(2, 0x12, &v);
        o->state++;
        break;
    case 1:
        p = (TObj *)o->d90;
        if (p->b04 != 2) break;
        p->b04 = 3;
        o->anim = FACTORY_NPC_DEFS_ANIMS[o->subtype].anims[0];
        AnimLoadDuration(o);
        o->state++;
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
