// FUNC 80129fb4 1776 X000
// MATCHING 80129fb4 1776
#include "TOBJ.H"
typedef struct { unsigned char b0, b1; char p2[8]; unsigned char b0a, b0b; char p0c[2]; short w0e; } X;
extern char MOVE_TABLE_1[];
extern unsigned char KOMA_PIG_RAND_TABLE[];
extern unsigned char KOMA_PIG_RAND_ANIM_TABLE[];
extern unsigned char KOMA_PIG_ANIM_BOXES[];
extern unsigned short *KOMA_PIG_ANIMS_B[]; /* same table as KOMA_PIG_ANIMS: a second name keeps case 3 from being cross-jumped into case 4 */
extern unsigned short *KOMA_PIG_ANIMS[], *D_8013A178[], *D_8013A17C[], *D_8013A188[], *D_8013A200[];
extern unsigned short PLAYER_H_WHOLE;
extern short PLAYER_Y_WHOLE;
extern unsigned short PLAYER_D_WHOLE;
extern unsigned short D_1F800172[]; /* PLAYER_D_WHOLE */
extern int FUN_8001f9e0(void); /* Rand */
extern void applyFrameVelocityY(TObj *);
extern void FUN_8001f8e4(TObj *); /* ObjSetFacingToPlayer */
extern void FUN_8001e560(int, int); /* SfxPlay2 */
extern void komaPigAnimAdvance(TObj *);
extern int enemyProbeGround(TObj *);
extern int enemyCheckWallAhead(TObj *);
extern unsigned char enemyPickActionByPlayerDistance(TObj *);
extern int AnimAdvanceWithBox(TObj *);

/* State 0 of the Koma pig: stands still and turns around. */
void komaPigState0(TObj *o)
{
    X *x = (X *)((char *)o + 0xb4);
    unsigned char *p;
    unsigned short *a;
    short s;
    short t;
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
        if (KOMA_PIG_RAND_TABLE[FUN_8001f9e0() & 0xf] != 0) o->timer = 0x60;
        o->wac = 7;
        a = D_8013A17C[0];
        goto common;
    case 2:
        if (--o->timer == -1) o->substep++;
        komaPigAnimAdvance(o);
        o->y.p.whole += 4;
        if (enemyProbeGround(o) == 0 && x->w0e++ > 3) {
            x->b0a = 1;
            x->b0b = 2;
            o->state = 7;
            o->substep = 0;
            break;
        }
        k = enemyCheckWallAhead(o);
        if (k != 0) {
            if (k == 1) {
                o->substep = 8;
                break;
            }
            o->substep = 8;
            if ((unsigned short)(o->d->p.whole - PLAYER_D_WHOLE + 0x2d) > 0x5a) break;
            if ((unsigned short)(o->h->p.whole - PLAYER_H_WHOLE + 0x60) > 0xc0) break;
            if (PLAYER_Y_WHOLE < o->y.p.whole + 0x10) break;
            o->substep = 13;
            o->timer = 0x50;
            o->wac = 0x28;
            a = D_8013A200[0];
            goto common;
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
        m = KOMA_PIG_RAND_ANIM_TABLE[FUN_8001f9e0() & 0xf];
        o->wac = m;
        a = KOMA_PIG_ANIMS_B[m];
        goto common;
    case 4:
        applyFrameVelocityY(o);
        enemyProbeGround(o);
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
        enemyProbeGround(o);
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
        t = 0x5a;
        goto c10;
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
        enemyProbeGround(o);
        break;
    case 8:
        o->wac = 6;
        o->substep++;
        a = D_8013A178[0];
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
        enemyProbeGround(o);
        break;
    case 10:
        t = 0x3c;
    c10:
        o->timer = t;
        o->b9d = 0;
        o->wac = 10;
        o->substep++;
        a = D_8013A188[0];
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
        enemyProbeGround(o);
        break;
    case 13:
        AnimAdvanceWithBox(o);
        if (--o->timer != -1) break;
        o->animFrame = 0;
        o->substep = 0;
        if ((unsigned short)(o->d->p.whole - D_1F800172[0] + 0x2d) > 0x5a) break;
        if ((unsigned short)(o->h->p.whole - PLAYER_H_WHOLE + 0x40) > 0x80) break;
        if (PLAYER_Y_WHOLE < o->y.p.whole + 0x10) break;
        o->animFrame = 1;
        x->b0a = 1;
        x->b0b = 2;
        o->state = 6;
        o->substep = 0;
        break;
    }
}
