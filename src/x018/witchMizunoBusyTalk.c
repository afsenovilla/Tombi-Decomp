// FUNC 801182fc 656 X018
// MATCHING 801182fc 656
#include "gv2.h"
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"
typedef struct { short v[6]; } V6;
typedef struct { void **anims; int a; int b; } AT;
typedef struct {
    TObj t;
    char pad[0x12];
    unsigned short wd2;
} TO2;
extern AT WITCH_MIZUNO_DEFS_ANIMS[];
extern short DRAW_FROZEN;
extern void AnimJump(TObj *, int);
extern int AnimAdvance(TObj *);
extern int showMessageBoxDirect(int, int, V6 *);

/* Sets an animation of the object. */
static __inline__ void setAnim(TO2 *o, unsigned short n)
{
    if (o->wd2 != n) {
        o->t.anim = WITCH_MIZUNO_DEFS_ANIMS[o->t.subtype].anims[n];
        AnimJump(&o->t, 0);
        o->wd2 = n;
    }
}

/* The Witch Mizuno says that she is busy with a spell. */
void witchMizunoBusyTalk(TO2 *o)
{
    V6 v;
    TObj *p;

    switch (o->t.state) {
    case 0:
        if (o->t.b68 == 0) break;
        v = *(V6 *)&o->t.a;
        ((unsigned char*)&GVARS.b42)[0] = 1;
        ((unsigned char*)&GVARS.b3f)[0] = 1;
        GV2.bb0 = 2;
        ((unsigned char*)&PLAYER.obj.b04)[0] = 5;
        ((unsigned char*)&PLAYER.obj.step)[0] = 0;
        ((unsigned char*)&PLAYER.obj.state)[0] = 0;
        o->t.wbc = o->t.animFrame;
        o->t.animFrame = o->t.b68 & 1;
        setAnim(o, 4);
        v = *(V6 *)&o->t.a;
        o->t.d90 = showMessageBoxDirect(3, 5, &v);
        o->t.state++;
        break;
    case 1:
        AnimAdvance(&o->t);
        p = (TObj *)o->t.d90;
        if (p->b04 != 2) break;
        p->b04 = 3;
        o->t.state = 9;
        break;
    case 8:
        if (--o->t.timer > 0) break;
        o->t.state = 9;
        break;
    case 9:
        ((unsigned char*)&GVARS.b3f)[0] = 0;
        ((unsigned char*)&GVARS.b42)[0] = 0;
        ((short*)&PLAYER.obj.wb2)[0] = 0;
        DRAW_FROZEN = 0;
        setAnim(o, 1);
        o->t.animFrame = o->t.wbc;
        ((unsigned char*)&PLAYER.obj.b04)[0] = 1;
        ((unsigned char*)&PLAYER.obj.step)[0] = 0;
        ((unsigned char*)&PLAYER.obj.state)[0] = 0;
        o->t.b68 = 0;
        o->t.step = 0;
        o->t.state = 0;
        break;
    }
}
