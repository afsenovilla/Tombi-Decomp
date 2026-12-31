// FUNC 80117d70 696 X002
// MATCHING 80117d70 696
#include "gcd.h"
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
extern AT SEVEN_FRIENDS_NPC_DEFS_ANIMS[];
extern short DRAW_FROZEN;
extern void AnimJump(TObj *, int);
extern int AnimAdvance(TObj *);
extern void setEventStarted(int, int, int);
extern int showMessageBoxDirect(int, int, V6 *);

/* One of the friends says that they will wait there, or that the gate is open. */
void sevenFriendsWaitTalk(TO2 *o)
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
        if (o->wd2 != 0) {
            o->t.anim = SEVEN_FRIENDS_NPC_DEFS_ANIMS[o->t.subtype].anims[0];
            AnimJump(&o->t, 0);
            o->wd2 = 0;
        }
        o->t.wbc = o->t.animFrame;
        o->t.animFrame = o->t.b68 & 1;
        if (((unsigned char*)&GCD.bce41)[0] == 0xff) {
            o->t.d90 = showMessageBoxDirect(7, 0xb, &v);
        } else {
            o->t.d90 = showMessageBoxDirect(7, 6, &v);
        }
        o->t.state++;
        break;
    case 1:
        AnimAdvance(&o->t);
        p = (TObj *)o->t.d90;
        if (p->b04 != 2) break;
        p->b04 = 3;
        if (o->wd2 != 0) {
            o->t.anim = SEVEN_FRIENDS_NPC_DEFS_ANIMS[o->t.subtype].anims[0];
            AnimJump(&o->t, 0);
            o->wd2 = 0;
        }
        ((short*)&PLAYER.obj.wb2)[0] = 0;
        o->t.timer = 4;
        if (((unsigned char*)&GCD.bce44)[0] == 0) {
            setEventStarted(0xa0, 0, 0);
            o->t.timer = 200;
        }
        o->t.state = 2;
        break;
    case 2:
        AnimAdvance(&o->t);
        if (--o->t.timer != 0) {
            o->t.state = 9;
        }
        break;
    case 9:
        ((unsigned char*)&GVARS.b42)[0] = 0;
        ((unsigned char*)&GVARS.b3f)[0] = 0;
        ((short*)&PLAYER.obj.wb2)[0] = 0;
        o->t.animFrame = o->t.wbc;
        DRAW_FROZEN = 0;
        ((unsigned char*)&PLAYER.obj.b04)[0] = 1;
        ((unsigned char*)&PLAYER.obj.step)[0] = 0;
        ((unsigned char*)&PLAYER.obj.state)[0] = 0;
        o->t.b68 = 0;
        o->t.step = 0;
        o->t.state = 0;
        break;
    }
}
