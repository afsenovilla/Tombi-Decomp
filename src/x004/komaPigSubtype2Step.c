// FUNC 80123558 504 X004
// MATCHING 80123558 504
#include "spad.h"
#include "TOBJ.H"

extern char MOVE_TABLE_1[];
extern unsigned char KOMA_PIG_ANIM_BOXES[];
extern unsigned short *D_80133B98[];
extern int AnimAdvanceWithBox(TObj *);
extern void applyFrameVelocityY(TObj *);
extern int komaPigCheckLanded(TObj *);

/* Start of the third kind of Koma pig: waits in another pose until the player comes near. */
void komaPigSubtype2Step(TObj *o)
{
    unsigned short *a;
    unsigned char *p;
    unsigned short dx;

    switch (o->state) {
    case 0:
        o->movetab = MOVE_TABLE_1;
        o->b69 = 0;
        o->wac = 0xf;
        o->state++;
        a = D_80133B98[0];
        o->anim = a;
        p = &KOMA_PIG_ANIM_BOXES[a[1] * 4];
        o->box0 = *p++;
        o->box1 = *p++;
        o->box2 = *p;
        o->box3 = p[1];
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
        if ((unsigned short)(o->d->p.whole - (*(unsigned short*)((char*)&SPAD.i170 + 2)) + 0x2d) >= 0x5b ||
            dx >= 0xc1) {
            o->timer = 0;
        } else if (o->timer++ >= 0x46) {
            o->timer = 10;
            o->state++;
        }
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
