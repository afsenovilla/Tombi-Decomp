// FUNC 8012c2c8 720 X000
// MATCHING 8012c2c8 720
#include "TOBJ.H"
extern char MOVE_TABLE_1[];
extern unsigned short *D_8013A214[];
extern unsigned short *D_8013A220[];
extern unsigned short *D_8013A268[];
extern unsigned short *D_8013A254[];
extern unsigned short *D_8013A18C[];
extern unsigned char KOMA_PIG_ANIM_BOXES[];
extern unsigned short PLAYER_H_WHOLE;
extern unsigned short PLAYER_D_WHOLE;
extern int AnimAdvanceWithBox(TObj *);
extern void applyFrameVelocityY(TObj *);
extern int enemyProbeGround(TObj *);

/* Sets the collision box of the object for its animation. */
static __inline__ void SetBox(TObj *o)
{
    unsigned char *p;
    p = &KOMA_PIG_ANIM_BOXES[((unsigned short *)o->anim)[1] * 4];
    o->box0 = *p++;
    o->box1 = *p++;
    o->box2 = *p++;
    o->box3 = *p;
    o->animTimer = ((unsigned short *)o->anim)[3] & 0x3fff;
}

/* Start of Koma pig variants 3 and 10: waits on the ground until the player comes near. */
void komaPigSubtype03Step(TObj *o)
{
    unsigned short *w = (unsigned short *)&o->wb4;
    unsigned short dx, dz;
    switch (o->state) {
    case 0:
        o->movetab = MOVE_TABLE_1;
        o->b69 = 0;
        o->wac = 0x2d;
        o->state++;
        o->anim = D_8013A214[0];
        SetBox(o);
        break;
    case 1:
        AnimAdvanceWithBox(o);
        applyFrameVelocityY(o);
        if (enemyProbeGround(o)) {
            o->d8c = w[1];
            o->timer = 0;
            o->state++;
        }
        break;
    case 2:
        AnimAdvanceWithBox(o);
        dx = o->h->p.whole - PLAYER_H_WHOLE + 0xa0;
        dz = o->d->p.whole - PLAYER_D_WHOLE + 0x2d;
        if (dx > 0x140) {
            o->timer = 0;
            break;
        }
        if (o->timer++ < 0x3c) break;
        if (dz < 0x5a) {
            o->state = 3;
        } else {
            o->state = 5;
        }
        break;
    case 3:
        o->timer = 0xb4;
        o->wac = 0x30;
        o->state++;
        o->anim = D_8013A220[0];
        SetBox(o);
        break;
    case 4:
        AnimAdvanceWithBox(o);
        if (--o->timer == -1) {
            o->state = 8;
            o->wac = 0x42;
            o->anim = D_8013A268[0];
            SetBox(o);
        }
        break;
    case 5:
        o->wac = 0x3d;
        o->state++;
        o->anim = D_8013A254[0];
        SetBox(o);
        break;
    case 6:
        if (AnimAdvanceWithBox(o)) {
            o->timer = 0xb4;
            o->wac = 0xb;
            o->state++;
            o->anim = D_8013A18C[0];
            SetBox(o);
        }
        break;
    case 7:
        AnimAdvanceWithBox(o);
        if (--o->timer == -1) goto next;
        break;
    case 8:
        if (AnimAdvanceWithBox(o)) {
        next:
            o->step++;
            o->state = 0;
        }
        break;
    }
}
