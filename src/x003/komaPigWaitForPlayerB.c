// FUNC 801241c0 504 X003
// MATCHING 801241c0 504
#include "spad.h"
#include "TOBJ.H"
extern char MOVE_TABLE_1[];
extern unsigned short *D_80138794[];
extern unsigned char KOMA_PIG_ANIM_BOXES[];
extern int AnimAdvanceWithBox(TObj *);
extern void applyFrameVelocityY(TObj *);
extern int komaPigCheckLanded(TObj *);

/* The Koma pig waits in another pose until the player comes near. */
void komaPigWaitForPlayerB(TObj *o)
{
    unsigned short *a;
    unsigned short dx, dz;

    switch (o->state) {
    case 0:
        o->movetab = MOVE_TABLE_1;
        o->b69 = 0;
        o->wac = 0x27;
        o->state++;
        a = D_80138794[0];
        o->anim = a;
        {
            unsigned char *pp = &KOMA_PIG_ANIM_BOXES[a[1] * 4];
            o->box0 = *pp++;
            o->box1 = *pp++;
            o->box2 = *pp;
            o->box3 = pp[1];
        }
        o->animTimer = ((unsigned short *)o->anim)[3] & 0x3fff;
        break;
    case 1:
        AnimAdvanceWithBox(o);
        applyFrameVelocityY(o);
        if (komaPigCheckLanded(o)) {
            o->timer = 0;
            o->state++;
        }
        break;
    case 2:
        AnimAdvanceWithBox(o);
        dx = o->h->p.whole - (*(unsigned short*)((char*)&SPAD.i168 + 2)) + 0x60;
        dz = o->d->p.whole - (*(unsigned short*)((char*)&SPAD.i170 + 2)) + 0x2d;
        if (dz >= 0x5b || dx >= 0xc1) {
            o->timer = 0;
            break;
        }
        if (o->timer++ < 0x46)
            break;
        o->timer = 10;
        o->state++;
        break;
    case 3:
        AnimAdvanceWithBox(o);
        if (--o->timer == -1) {
            o->step = 1;
            o->state = 0;
            o->substep = 6;
            o->b69 = 0;
            o->b68 = 0;
        }
        break;
    }
}
