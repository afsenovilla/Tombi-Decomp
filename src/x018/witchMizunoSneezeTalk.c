// FUNC 80118f14 712 X018
// MATCHING 80118f14 712
#include "gcd.h"
#include "gv2.h"
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"
typedef struct { short v[6]; } V6;
typedef struct { void **anims; int a; int b; } AT;
extern AT WITCH_MIZUNO_DEFS_ANIMS[];
extern short DRAW_FROZEN;
extern void FUN_8001fe94(TObj *, int); /* AnimJump */
extern int FUN_8001fec0(TObj *); /* AnimAdvance */
extern int showMessageBoxDirect(int, int, V6 *);
extern void setEventStarted(int, int, int);

#define WD2(o) (*(unsigned short *)((char *)(o) + 0xd2))

/* Sets an animation of the object. */
static __inline__ void setanim(TObj *o, short n)
{
    if (WD2(o) != n) {
        o->anim = WITCH_MIZUNO_DEFS_ANIMS[o->subtype].anims[n];
        FUN_8001fe94(o, 0);
        WD2(o) = n;
    }
}

/* The Witch Mizuno has a cold and sneezes. */
void witchMizunoSneezeTalk(TObj *o)
{
    V6 v;
    TObj *p;

    switch (o->state) {
    case 0:
        if (o->b68 == 0) break;
        v = *(V6 *)&o->a;
        ((unsigned char*)&GVARS.b42)[0] = 1;
        ((unsigned char*)&GVARS.b3f)[0] = 1;
        GV2.bb0 = 2;
        ((unsigned char*)&PLAYER.obj.b04)[0] = 5;
        ((unsigned char*)&PLAYER.obj.step)[0] = 0;
        ((unsigned char*)&PLAYER.obj.state)[0] = 0;
        o->wbc = o->animFrame;
        o->animFrame = o->b68 & 1;
        setanim(o, 4);
        v = *(V6 *)&o->a;
        o->d90 = showMessageBoxDirect(3, 0xb, &v);
        o->state++;
        break;
    case 1:
        FUN_8001fec0(o);
        p = (TObj *)o->d90;
        if (p->b04 != 2) break;
        p->b04 = 3;
        o->timer = 4;
        if (((unsigned char*)&GCD.bce28)[0] == 0) {
            setEventStarted(0x84, 0, 0);
            o->timer = 200;
        }
        o->state = 8;
        setanim(o, 1);
        break;
    case 8:
        if (--o->timer > 0) break;
        o->state = 9;
        break;
    case 9:
        ((unsigned char*)&GVARS.b3f)[0] = 0;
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
