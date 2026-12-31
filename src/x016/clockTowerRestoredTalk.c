// FUNC 80117b40 500 X016
// MATCHING 80117b40 500
#include "gv2.h"
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"
typedef struct { short v[6]; } V6;
typedef struct { void **anims; int a; int b; } AT;
extern AT CLOCK_TOWER_RESTORED_NPC_DEFS_ANIMS[];
extern short DRAW_FROZEN;
extern void AnimLoadDuration(TObj *);
extern void AnimAdvance(TObj *);
extern int showMessageBoxDirect(int, int, V6 *);

/* Conversation about the Clock Tower, which works again, and its dangerous gears room. */
void clockTowerRestoredTalk(TObj *o)
{
    V6 v;
    TObj *q;

    switch (o->state) {
    case 0:
        if (o->b68 == 0) break;
        v = *(V6 *)&o->a;
        ((unsigned char*)&PLAYER.obj.b04)[0] = 5;
        ((unsigned char*)&GVARS.b42)[0] = 1;
        ((unsigned char*)&GVARS.b3f)[0] = 1;
        ((unsigned char*)&PLAYER.obj.step)[0] = 0;
        ((unsigned char*)&PLAYER.obj.state)[0] = 0;
        GV2.bb0 = 2;
        o->wbc = o->animFrame;
        o->anim = CLOCK_TOWER_RESTORED_NPC_DEFS_ANIMS[o->subtype].anims[2];
        AnimLoadDuration(o);
        o->animFrame = o->b68 & 1;
        o->d90 = showMessageBoxDirect(2, 0xc, &v);
        o->state = 1;
        break;
    case 1:
        AnimAdvance(o);
        q = (TObj *)o->d90;
        if (q->b04 != 2) break;
        q->b04 = 3;
        o->anim = CLOCK_TOWER_RESTORED_NPC_DEFS_ANIMS[o->subtype].anims[0];
        AnimLoadDuration(o);
        o->state = 9;
        break;
    case 9:
        ((unsigned char*)&GVARS.b42)[0] = 0;
        ((unsigned char*)&GVARS.b3f)[0] = 0;
        ((short*)&PLAYER.obj.wb2)[0] = 0;
        o->animFrame = o->wbc;
        DRAW_FROZEN = 0;
        ((unsigned char*)&PLAYER.obj.b04)[0] = 1;
        ((unsigned char*)&PLAYER.obj.step)[0] = 0;
        ((unsigned char*)&PLAYER.obj.state)[0] = 0;
        o->b68 = 0;
        o->step = 0;
        o->state = 0;
        break;
    }
}
