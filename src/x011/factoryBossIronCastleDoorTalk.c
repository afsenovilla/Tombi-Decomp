// FUNC 80118328 708 X011
// MATCHING 80118328 708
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
extern void setEventStarted(int, int, int);

/* The boss of the factory talks about the old door of the Iron Castle and about making a bomb. */
void factoryBossIronCastleDoorTalk(TObj *o)
{
    V6 v;
    TObj *p;

    switch (o->state) {
    case 0:
        if (o->b68 == 0) break;
        ((unsigned char*)&GVARS.b42)[0] = 1;
        GV2.bb0 = 2;
        ((unsigned char*)&PLAYER.obj.b04)[0] = 5;
        ((unsigned char*)&PLAYER.obj.step)[0] = 0;
        ((unsigned char*)&PLAYER.obj.state)[0] = 0;
        o->wbc = o->animFrame;
        o->animFrame = o->b68 & 1;
        v = *(V6 *)&o->a;
        o->anim = FACTORY_NPC_DEFS_ANIMS[o->subtype].anims[2];
        AnimLoadDuration(o);
        o->d90 = showMessageBoxDirect(2, 0xd, &v);
        o->state++;
        break;
    case 1:
        p = (TObj *)o->d90;
        if (p->b04 != 2) break;
        p->b04 = 3;
        setEventStarted(0x69, 0, 0);
        o->timer = 0x168;
        o->state++;
        break;
    case 2:
        if (--o->timer != 0) break;
        v = *(V6 *)&o->a;
        o->d90 = showMessageBoxDirect(2, 0xe, &v);
        o->state++;
        break;
    case 3: {
        TObj *q = (TObj *)o->d90;
        if (q->b04 != 2) break;
        q->b04 = 3;
        v = *(V6 *)&o->a;
        o->d90 = showMessageBoxDirect(2, 0xf, &v);
        o->state++;
        break;
    }
    case 4: {
        TObj *q = (TObj *)o->d90;
        if (q->b04 != 2) break;
        q->b04 = 3;
        o->anim = FACTORY_NPC_DEFS_ANIMS[o->subtype].anims[0];
        AnimLoadDuration(o);
        o->state++;
        break;
    }
    case 5:
        ((unsigned char*)&GVARS.b42)[0] = 0;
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
