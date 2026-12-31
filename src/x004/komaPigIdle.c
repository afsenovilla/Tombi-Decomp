// FUNC 80121d44 1480 X004
// MATCHING 80121d44 1480
#include "TOBJ.H"
typedef struct { unsigned char b0, b1; char p2[8]; unsigned char b0a, b0b; char p0c[2]; short w0e; } X;
extern char MOVE_TABLE_1[];
extern unsigned char D_80130FB4[];
extern unsigned char D_80130FC4[];
extern unsigned char KOMA_PIG_ANIM_BOXES[];
extern unsigned short *KOMA_PIG_ANIMS_B[]; /* same table as KOMA_PIG_ANIMS: a second name keeps case 3 from being cross-jumped into case 4 (as in X000 komaPigState0) */
extern unsigned short *KOMA_PIG_ANIMS[]; /* same table as KOMA_PIG_ANIMS: a second name keeps case 3 from being cross-jumped into case 4 */
extern unsigned short *KOMA_PIG_ANIMS_B[]; /* same table as KOMA_PIG_ANIMS: a second name keeps case 3 from being cross-jumped into case 4 (as in X000 komaPigState0) */
extern unsigned short *KOMA_PIG_ANIMS[], *D_80133B74[], *D_80133B78[];
extern char D_80133D68[];
extern char D_80133D8C[];
extern char D_80133DB0[];
extern char D_801341E0[];
extern char D_80134398[];
static unsigned *D_80133B84[5] = {
    (unsigned *)D_80133D68, (unsigned *)D_80133D8C, (unsigned *)D_80133DB0, (unsigned *)D_801341E0,
    (unsigned *)D_80134398,
};
extern int FUN_8001f9e0(void); /* Rand */
extern void applyFrameVelocityY(TObj *);
extern void FUN_8001f8e4(TObj *); /* ObjSetFacingToPlayer */
extern void FUN_8001e560(int, int); /* SfxPlay2 */
extern void komaPigAnimAdvanceX04(TObj *);
extern int komaPigCheckLanded(TObj *);
extern int komaPigCheckWall(TObj *);
extern unsigned char enemyPickActionByPlayerDistance(TObj *);
extern int AnimAdvanceWithBox(TObj *);

/* The Koma pig rests for a while. */
void komaPigIdle(TObj *o)
{
    X *x = (X *)((char *)o + 0xb4);
    unsigned char *p;
    unsigned short *a;
    short s;
    unsigned char r;
    unsigned char c;
    int k;
    int m;

    switch (o->substep) {
    case 12:
        o->substep = 0;
        o->animFrame = 1 - o->animFrame;
    case 0:
        o->movetab = MOVE_TABLE_1;
        x->b1 = 0;
        o->substep++;
    case 1:
        x->w0e = 0;
        o->b69 = 0;
        o->b9d = 0;
        o->timer = 0x38;
        o->substep++;
        if (D_80130FB4[FUN_8001f9e0() & 0xf] != 0) o->timer = 0x60;
        o->wac = 7;
        a = D_80133B78[0];
        goto common;
    case 2:
        if (--o->timer == -1) o->substep++;
        komaPigAnimAdvanceX04(o);
        o->y.p.whole += 4;
        if (komaPigCheckLanded(o) == 0 && x->w0e++ > 3) {
            x->b0b = 6;
            x->b0a = 0;
            o->state = 7;
            o->substep = 0;
            break;
        }
        if (komaPigCheckWall(o)) {
            o->substep = 8;
            break;
        }
        r = enemyPickActionByPlayerDistance(o);
        if (r != 0xff) {
            o->state = r;
            o->substep = 0;
        }
        break;
    case 3:
        c = x->b1;
        if (c == 3) {
            o->substep = 6;
            break;
        }
        x->b1 = c + 1;
        o->substep++;
        x->b0 = 0;
        m = D_80130FC4[FUN_8001f9e0() & 0xf];
        o->wac = m;
        a = KOMA_PIG_ANIMS_B[m];
        goto common;
    case 4:
        applyFrameVelocityY(o);
        komaPigCheckLanded(o);
        if (o->animTimer == 1) {
            k = AnimAdvanceWithBox(o);
            s = ((unsigned short *)o->anim)[2];
            if (s != 0) FUN_8001e560(s >> 8, s & 0xff);
        } else {
            k = AnimAdvanceWithBox(o);
        }
        if (k == 0) break;
        if (x->b0 == 0) {
            r = enemyPickActionByPlayerDistance(o);
            if (r != 0xff) {
                o->state = r;
                o->substep = 0;
            } else {
                o->substep = 1;
            }
            break;
        }
        o->wac = 3;
        o->substep++;
        if (x->b0 == 1) o->wac = 5;
        a = KOMA_PIG_ANIMS[o->wac];
        goto common;
    case 5:
        applyFrameVelocityY(o);
        komaPigCheckLanded(o);
        if (o->animTimer == 1) {
            k = AnimAdvanceWithBox(o);
            s = ((unsigned short *)o->anim)[2];
            if (s != 0) FUN_8001e560(s >> 8, s & 0xff);
        } else {
            k = AnimAdvanceWithBox(o);
        }
        if (k == 0) break;
        r = enemyPickActionByPlayerDistance(o);
        if (r != 0xff) {
            o->state = r;
            o->substep = 0;
        } else {
            o->substep = 1;
        }
        break;
    case 6:
        o->timer = 0x5a;
        o->wac = 10;
        o->movetab = MOVE_TABLE_1;
        o->b9d = 0;
        o->b9c = 0;
        o->substep++;
        a = KOMA_PIG_ANIMS[o->wac];
        goto common;
    case 7:
        if (--o->timer == -1) {
            FUN_8001f8e4(o);
            o->state = 0;
            o->substep = 0;
            r = enemyPickActionByPlayerDistance(o);
            if (r == 0xff) break;
            o->state = r;
        }
        AnimAdvanceWithBox(o);
        applyFrameVelocityY(o);
        komaPigCheckLanded(o);
        break;
    case 8:
        o->wac = 6;
        o->substep++;
        a = D_80133B74[0];
        goto common;
    case 9:
        if (o->animTimer == 1) {
            k = AnimAdvanceWithBox(o);
            s = ((unsigned short *)o->anim)[2];
            if (s != 0) FUN_8001e560(s >> 8, s & 0xff);
        } else {
            k = AnimAdvanceWithBox(o);
        }
        if (k != 0) o->substep++;
        applyFrameVelocityY(o);
        komaPigCheckLanded(o);
        break;
    case 10:
        o->timer = 0x3c;
        o->b9d = 0;
        o->wac = 10;
        o->substep++;
        a = D_80133B84[0];
    common:
        o->anim = a;
        p = &KOMA_PIG_ANIM_BOXES[a[1] * 4];
        o->box0 = *p++;
        o->box1 = *p++;
        o->box2 = *p++;
        o->box3 = *p++;
        o->animTimer = ((unsigned short *)o->anim)[3] & 0x3fff;
        break;
    case 11:
        if (--o->timer == -1) {
            o->substep = 12;
            r = enemyPickActionByPlayerDistance(o);
            if (r == 0xff) break;
            o->state = r;
            o->substep = 0;
        }
        AnimAdvanceWithBox(o);
        applyFrameVelocityY(o);
        komaPigCheckLanded(o);
        break;
    }
}
