// FUNC 80102f40 700 X014
// MATCHING 80102f40 700
// VERSION BETA_980203 x00 80106ED8 692
#if defined(VERSION_BETA_980203)
// Beta version of PAL x014 80102F40 (playerBiteHoldType03.c): PAL C of src/x014/playerBiteHoldType03.c (playerBiteHoldType03, twin score 0.992), edited (tools/jp_autofix.py edits) [-O2 -G0] (tools/demo_sweep.py)
#include "TOBJ.H"
extern TObj *BITTEN_OBJECT;
extern unsigned short PAD_PRESSED;
extern unsigned char GAME_PLAYER_MODE;
extern unsigned short JOYPAD_STATE;
extern unsigned short BUTTON_MASK_B;
extern void ObjMotionStep(TObj *);
extern void PlayerSetAnimIfChanged(TObj *, int);
extern short probeSidesAndApplyTileResponse(TObj *, int, int);
extern void playerSetSlopeTilt(TObj *, int);

/* The player holds on to a bitten object of types 3, 0x12 or 0x2B. */
void playerBiteHoldType03(TObj *o)
{
    short flag;
    volatile unsigned short *pad;

    switch (o->state) {
    case 1:
        o->timer++;
        if (BITTEN_OBJECT->type == 3)
            BITTEN_OBJECT->d8c = 0;
        else if (BITTEN_OBJECT->type == 0x1f)
            BITTEN_OBJECT->d8c = 0;
        ObjMotionStep(o);
        flag = 0;
        if (o->y.p.whole + BITTEN_OBJECT->box2 >= BITTEN_OBJECT->y.p.whole) {
            flag = 1;
            BITTEN_OBJECT->y.p.whole = o->y.p.whole + o->wba;
        } else {
            o->y.p.whole += 8;
        }
        if (o->velX < 0) {
            if (o->h->p.whole > BITTEN_OBJECT->h->p.whole) {
                o->h->p.whole -= 8;
            } else {
                o->h->p.whole = BITTEN_OBJECT->h->p.whole;
                if (flag)
                    PlayerSetAnimIfChanged(o, 0x23);
            }
        } else {
            if (o->h->p.whole >= BITTEN_OBJECT->h->p.whole) {
                o->h->p.whole = BITTEN_OBJECT->h->p.whole;
                if (flag)
                    PlayerSetAnimIfChanged(o, 0x23);
            } else {
                o->h->p.whole += 8;
            }
        }
        if (BITTEN_OBJECT->b69 || o->b69 || probeSidesAndApplyTileResponse(o, 0, 1) || o->timer > 0x14) {
            o->timer = 0;
            PlayerSetAnimIfChanged(o, 0x23);
            *(unsigned char *)&o->wac = 3;
            o->b9c = 0;
            o->velX = 0;
            o->velY = 0;
            BITTEN_OBJECT->animFrame = o->animFrame & 1;
            o->h->p.whole = BITTEN_OBJECT->h->p.whole;
            BITTEN_OBJECT->y.p.whole = o->y.p.whole + o->wba;
            playerSetSlopeTilt(o, 0);
            o->state = 2;
        }
        break;
    case 2:
        pad = &PAD_PRESSED;
        if (*pad & 0x80)
            o->animFrame = 1;
        if (*pad & 0x20)
            o->animFrame = 0;
        o->h->p.whole = BITTEN_OBJECT->h->p.whole;
        BITTEN_OBJECT->y.p.whole = o->y.p.whole + o->wba;
        if (JOYPAD_STATE & BUTTON_MASK_B) {
            o->b9c = 1;
            o->b69 = 0;
            o->wb2 = 0;
            o->step = 0xf;
            o->state = 0;
        }
        break;
    }
}
#else
#include "TOBJ.H"
extern TObj *BITTEN_OBJECT;
extern unsigned short PAD_PRESSED;
extern unsigned char GAME_PLAYER_MODE;
extern unsigned short JOYPAD_STATE;
extern unsigned short BUTTON_MASK_B;
extern void ObjMotionStep(TObj *);
extern void PlayerSetAnimIfChanged(TObj *, int);
extern short probeSidesAndApplyTileResponse(TObj *, int, int);
extern void playerSetSlopeTilt(TObj *, int);

/* The player holds on to a bitten object of types 3, 0x12 or 0x2B. */
void playerBiteHoldType03(TObj *o)
{
    short flag;
    volatile unsigned short *pad;

    switch (o->state) {
    case 1:
        o->timer++;
        if (BITTEN_OBJECT->type == 3)
            BITTEN_OBJECT->d8c = 0;
        else if (BITTEN_OBJECT->type == 0x1f)
            BITTEN_OBJECT->d8c = 0;
        ObjMotionStep(o);
        flag = 0;
        if (o->y.p.whole + BITTEN_OBJECT->box2 >= BITTEN_OBJECT->y.p.whole) {
            flag = 1;
            BITTEN_OBJECT->y.p.whole = o->y.p.whole + o->wba;
        } else {
            o->y.p.whole += 8;
        }
        if (o->velX < 0) {
            if (o->h->p.whole > BITTEN_OBJECT->h->p.whole) {
                o->h->p.whole -= 8;
            } else {
                o->h->p.whole = BITTEN_OBJECT->h->p.whole;
                if (flag)
                    PlayerSetAnimIfChanged(o, 0x23);
            }
        } else {
            if (o->h->p.whole >= BITTEN_OBJECT->h->p.whole) {
                o->h->p.whole = BITTEN_OBJECT->h->p.whole;
                if (flag)
                    PlayerSetAnimIfChanged(o, 0x23);
            } else {
                o->h->p.whole += 8;
            }
        }
        if (BITTEN_OBJECT->b69 || o->b69 || probeSidesAndApplyTileResponse(o, 0, 1) || o->timer > 0x14) {
            o->timer = 0;
            PlayerSetAnimIfChanged(o, 0x23);
            *(unsigned char *)&o->wac = 3;
            o->b9c = 0;
            o->velX = 0;
            o->velY = 0;
            BITTEN_OBJECT->animFrame = o->animFrame & 1;
            o->h->p.whole = BITTEN_OBJECT->h->p.whole;
            BITTEN_OBJECT->y.p.whole = o->y.p.whole + o->wba;
            playerSetSlopeTilt(o, 0);
            o->state = 2;
        }
        break;
    case 2:
        pad = &PAD_PRESSED;
        if (*pad & 0x80)
            o->animFrame = 1;
        if (*pad & 0x20)
            o->animFrame = 0;
        o->h->p.whole = BITTEN_OBJECT->h->p.whole;
        BITTEN_OBJECT->y.p.whole = o->y.p.whole + o->wba;
        if (JOYPAD_STATE & BUTTON_MASK_B) {
            GAME_PLAYER_MODE = 0;
            o->b9c = 1;
            o->b69 = 0;
            o->wb2 = 0;
            o->step = 0xf;
            o->state = 0;
        }
        break;
    }
}
#endif
