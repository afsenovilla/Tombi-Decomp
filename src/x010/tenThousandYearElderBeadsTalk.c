// FUNC 80125fb4 1280 X010
// MATCHING 80125fb4 1280
#include "gcd.h"
#include "plx.h"
#include "gvars.h"
#include "player.h"
/* Case 8 calls through an asm-named alias (smb2) so jump2 does not cross-jump case 5 into it at the call;
   the asm("") after its d90 store keeps sched2 from hoisting the subtype load, so the merge starts at setanim.
   The pinned a2 temp makes case 8 load its args in a2,a0,a1 order. */
#include "TOBJ.H"
typedef struct { short v[6]; } V6;
typedef struct { void **anims; int a; int b; } AT;
extern AT TEN_THOUSAND_YEAR_ELDER_DEFS_ANIMS[];
extern unsigned char GAME_PLAYER_HEALTH, GAME_PLAYER_MAX_HEALTH;
extern void FUN_8001fe94(TObj *, int); /* AnimJump */
extern int showMessageBoxDirect(int, int, V6 *);
extern int smb2(int, int, V6 *) asm("showMessageBoxDirect");
extern void setEventComplete(int, int);
extern void setEventStarted(int, int, int);
extern void FUN_80026e0c(int, int); /* removeItemFromInventory */
extern void FUN_80026c50(int, int, int); /* addItemToInventory */
extern void FUN_8001e4f0(int); /* playSFX */

/* Sets an animation of the object. */
static __inline__ void setanim(TObj *o, int n)
{
    o->anim = TEN_THOUSAND_YEAR_ELDER_DEFS_ANIMS[o->subtype].anims[n];
    FUN_8001fe94(o, 0);
}

/* The 10000 Year Old Man gets the math beads back, tells the story of the Evil Pigs and gives the key to
 * the underground maze. */
void tenThousandYearElderBeadsTalk(TObj *o)
{
    V6 v;
    short i;
    unsigned char *c;

    switch (o->state) {
    case 0:
        PLAYER.obj.b04 = 5;
        PLAYER.obj.step = 0;
        PLAYER.obj.state = 0;
        GVARS.b3f = 1;
        GVARS.b42 = 1;
        o->state++;
        break;
    case 1:
        setEventComplete(0x7e, 0);
        o->timer = 300;
        o->state++;
        break;
    case 2:
        if (--o->timer > 0) break;
        v = *(V6 *)&o->a;
        o->d90 = showMessageBoxDirect(5, 6, &v);
        setanim(o, 2);
        for (i = 0; i < 10; i++)
            FUN_80026e0c(i + 0x43, ((unsigned char*)&GCD.bd0e7)[i]);
        o->state++;
        break;
    case 3:
        {
        TObj *p = (TObj *)o->d90;
        if (p->b04 != 2) break;
        p->b04 = 3;
        FUN_80026c50(0x2c, 1, 1);
        v = *(V6 *)&o->a;
        o->d90 = showMessageBoxDirect(5, 7, &v);
        o->state++;
        }
        break;
    case 4:
        {
        TObj *p = (TObj *)o->d90;
        if (p->b04 != 2) break;
        p->b04 = 3;
        setanim(o, 0);
        o->timer = 0x3c;
        o->state++;
        }
        break;
    case 5:
        if (--o->timer > 0) break;
        v = *(V6 *)&o->a;
        o->d90 = showMessageBoxDirect(5, 8, &v);
        setanim(o, 2);
        o->state++;
        break;
    case 6:
        {
        TObj *p = (TObj *)o->d90;
        if (p->b04 != 2) break;
        p->b04 = 3;
        FUN_80026c50(0x95, 1, 1);
        setanim(o, 0);
        setEventStarted(0x9c, 0, 0);
        o->timer = 300;
        o->state++;
        }
        break;
    case 7:
        if (--o->timer <= 0) o->state++;
        break;
    case 8:
        PLAYER.obj.b04 = 5;
        PLAYER.obj.step = 0;
        PLAYER.obj.state = 0;
        GVARS.b3f = 1;
        GVARS.b42 = 1;
        v = *(V6 *)&o->a;
        { register int a asm("$4"); register int b asm("$5"); register V6 *p asm("$6");
        p = &v; asm("" : "=r"(p) : "0"(p)); a = 5; asm("" : "=r"(a) : "0"(a)); b = 9;
        o->d90 = smb2(a, b, p); }
        asm("");
        setanim(o, 2);
        o->state++;
        break;
    case 9:
        {
        TObj *p = (TObj *)o->d90;
        if (p->b04 != 2) break;
        p->b04 = 3;
        c = &GAME_PLAYER_HEALTH;
        {unsigned char t = GAME_PLAYER_MAX_HEALTH; if (*c < t) { unsigned short u = t; PLX.s6108 = u; PLX.s610a = u; *c = u;
            FUN_8001e4f0(10);
        }}
        setanim(o, 0);
        PLAYER.obj.b04 = 1;
        GVARS.b3f = 0;
        GVARS.b42 = 0;
        PLAYER.obj.wb2 = 0;
        PLAYER.obj.step = 0;
        PLAYER.obj.state = 0;
        o->animFrame = 1;
        o->b68 = 0;
        o->step = 0;
        o->state = 0;
        }
        break;
    }
}
