// FUNC 80128114 496 X004
// MATCHING 80128114 496
// VERSION SLPS_01144 x04 801268A4 508
#if defined(VERSION_SLPS_01144)
#include "gcd.h"
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"
typedef struct { short v[6]; } V6;
typedef struct { void **anims; int a; int b; } AT;
extern AT MERMAID_DEFS_ANIMS[];
extern void AnimJump(TObj *, int);
extern int showMessageBoxDirect(int, int, V6 *);

/* The mermaid asks for the necklace that is in the waterfall and gives an item. */
void func_801268A4(TObj *o)
{
    V6 v;
    TObj *p;

    switch (o->state) {
    case 0:
        ((unsigned char*)&PLAYER.obj.b04)[0] = 5;
        ((unsigned char*)&PLAYER.obj.step)[0] = 0;
        ((unsigned char*)&PLAYER.obj.state)[0] = 0;
        ((unsigned char*)&GVARS.b3f)[0] = 1;
        ((unsigned char*)&GVARS.b42)[0] = 1;
        o->state++;
        break;
    case 1:
        ((unsigned char*)&GVARS.b3e)[0] = 1;
        v = *(V6 *)&o->a;
        if (GCD.bce3d == 0xff)
            o->d90 = showMessageBoxDirect(4, 9, &v);
        else if (GCD.bce3d != 0)
            o->d90 = showMessageBoxDirect(4, 3, &v);
        else
            o->d90 = showMessageBoxDirect(4, 0, &v);
        o->anim = MERMAID_DEFS_ANIMS[o->subtype].anims[2];
        AnimJump(o, 0);
        o->state++;
        break;
    case 2:
        p = (TObj *)o->d90;
        if (p->b04 != 2) break;
        p->b04 = 3;
        o->anim = MERMAID_DEFS_ANIMS[o->subtype].anims[0];
        AnimJump(o, 0);
        o->state++;
        break;
    case 3:
        ((unsigned char*)&PLAYER.obj.b04)[0] = 1;
        ((unsigned char*)&GVARS.b3f)[0] = 0;
        ((unsigned char*)&GVARS.b42)[0] = 0;
        ((unsigned char*)&GVARS.b3e)[0] = 0;
        ((short*)&PLAYER.obj.wb2)[0] = 0;
        ((unsigned char*)&PLAYER.obj.step)[0] = 0;
        ((unsigned char*)&PLAYER.obj.state)[0] = 0;
        o->animFrame = 1;
        o->b68 = 0;
        o->step = 0;
        o->state = 0;
        break;
    }
}
#else
#include "gcd.h"
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"
typedef struct { short v[6]; } V6;
typedef struct { void **anims; int a; int b; } AT;
extern AT MERMAID_DEFS_ANIMS[];
extern void AnimJump(TObj *, int);
extern int showMessageBoxDirect(int, int, V6 *);

/* The mermaid asks for the necklace that is in the waterfall and gives an item. */
void mermaidNecklaceTalk(TObj *o)
{
    V6 v;
    TObj *p;

    switch (o->state) {
    case 0:
        ((unsigned char*)&PLAYER.obj.b04)[0] = 5;
        ((unsigned char*)&PLAYER.obj.step)[0] = 0;
        ((unsigned char*)&PLAYER.obj.state)[0] = 0;
        ((unsigned char*)&GVARS.b3f)[0] = 1;
        ((unsigned char*)&GVARS.b42)[0] = 1;
        o->state++;
        break;
    case 1:
        v = *(V6 *)&o->a;
        if (GCD.bce3d == 0xff)
            o->d90 = showMessageBoxDirect(4, 9, &v);
        else if (GCD.bce3d != 0)
            o->d90 = showMessageBoxDirect(4, 3, &v);
        else
            o->d90 = showMessageBoxDirect(4, 0, &v);
        o->anim = MERMAID_DEFS_ANIMS[o->subtype].anims[2];
        AnimJump(o, 0);
        o->state++;
        break;
    case 2:
        p = (TObj *)o->d90;
        if (p->b04 != 2) break;
        p->b04 = 3;
        o->anim = MERMAID_DEFS_ANIMS[o->subtype].anims[0];
        AnimJump(o, 0);
        o->state++;
        break;
    case 3:
        ((unsigned char*)&PLAYER.obj.b04)[0] = 1;
        ((unsigned char*)&GVARS.b3f)[0] = 0;
        ((unsigned char*)&GVARS.b42)[0] = 0;
        ((unsigned char*)&GVARS.b3e)[0] = 0;
        ((short*)&PLAYER.obj.wb2)[0] = 0;
        ((unsigned char*)&PLAYER.obj.step)[0] = 0;
        ((unsigned char*)&PLAYER.obj.state)[0] = 0;
        o->animFrame = 1;
        o->b68 = 0;
        o->step = 0;
        o->state = 0;
        break;
    }
}
#endif
