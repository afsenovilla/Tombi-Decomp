// FUNC 80139770 420 X001
// MATCHING 80139770 420
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"

extern void *D_8013FACC[], *D_8013FAB8[];
extern TObj *showMessageBoxDirect(int, int, Fix16 *);
extern void FUN_8001fe6c(TObj *); /* AnimLoadDuration */
extern int FUN_8001fec0(TObj *); /* AnimAdvance */

/* Conversation with the keeper of the flower tower. */
void flowerTowerKeeperTalk(TObj *o)
{
    TObj *p;

    switch (o->state) {
    case 0:
        o->b68 = 0;
        o->state++;
        break;
    case 1:
        FUN_8001fec0(o);
        if (o->b68 == 0)
            break;
        o->state++;
        ((unsigned char*)&GVARS.b3f)[0] = 1;
        ((unsigned char*)&GVARS.b42)[0] = 1;
        ((unsigned char*)&PLAYER.obj.b04)[0] = 5;
        ((unsigned char*)&PLAYER.obj.step)[0] = 0;
        ((unsigned char*)&PLAYER.obj.state)[0] = 0;
        if (o->w98 == 0)
            o->d90 = (int)showMessageBoxDirect(2, 0x7e, &o->a);
        else
            o->d90 = (int)showMessageBoxDirect(2, 0x7f, &o->a);
        o->wac = 0xf;
        o->animFrame = o->b68 & 1;
        o->anim = D_8013FACC[0];
        FUN_8001fe6c(o);
        break;
    case 2:
        FUN_8001fec0(o);
        p = (TObj *)o->d90;
        if (p->b04 != 2)
            break;
        p->b04 = 3;
        ((unsigned char*)&GVARS.b3f)[0] = 0;
        ((unsigned char*)&GVARS.b42)[0] = 0;
        ((unsigned char*)&PLAYER.obj.b04)[0] = 1;
        ((unsigned char*)&PLAYER.obj.step)[0] = 0;
        ((unsigned char*)&PLAYER.obj.state)[0] = 0;
        o->wac = 10;
        o->animFrame = o->w98;
        o->anim = D_8013FAB8[0];
        FUN_8001fe6c(o);
        o->state = 0;
        break;
    }
}
