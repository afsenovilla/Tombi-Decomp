// FUNC 80123b20 320 X003
// MATCHING 80123b20 320
#include "TOBJ.H"
typedef struct A { short w0; unsigned short w2; unsigned short w4; unsigned short w6; } A;
typedef struct B { unsigned char c[4]; } B;
extern char MOVE_TABLE_1[];
extern unsigned char D_80135C5C[];
extern A *KOMA_PIG_ANIMS[];
extern B KOMA_PIG_ANIM_BOXES[];
extern int AnimAdvanceWithBox(TObj *);
extern void applyFrameVelocityY(TObj *);
extern int komaPigCheckLanded(TObj *);

/* The Koma pig stands in a fixed pose. */
void komaPigStandPose(TObj *o)
{
    unsigned char *p;

    switch (o->state) {
    case 0:
        o->movetab = MOVE_TABLE_1;
        o->b69 = 0;
        o->state++;
        o->wac = D_80135C5C[o->b0c];
        o->anim = KOMA_PIG_ANIMS[o->wac];
        { B *t = KOMA_PIG_ANIM_BOXES; p = t[((A *)o->anim)->w2].c; }
        o->box0 = *p++;
        o->box1 = *p++;
        o->box2 = *p;
        o->box3 = p[1];
        o->animTimer = ((A *)o->anim)->w6 & 0x3fff;
        break;
    case 1:
        AnimAdvanceWithBox(o);
        applyFrameVelocityY(o);
        if (komaPigCheckLanded(o) != 0) {
            o->timer = 0;
            o->state++;
        }
        break;
    case 2:
        AnimAdvanceWithBox(o);
        break;
    }
}
