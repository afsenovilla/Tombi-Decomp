// FUNC 8010ca18 912 X000
// MATCHING 8010ca18 912
// VERSION SLPS_01144 x00 8010C494 904
// VERSION BETA_980203 x00 80110880 904
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"
typedef struct {
    char pad0[2];
    short w02;
    char pad4[3];
    unsigned char b7;
    unsigned char b8;
    unsigned char b9;
    char pada[2];
    short w0c;
    short w0e;
    char pad10[0x18];
    unsigned short w28;
    unsigned short w2a;
    char pad2c[2];
    unsigned short w2e;
} G330;
#define OB(o, n) (((unsigned char *)(o))[n])
extern G330 *PLAYER_EXT;
extern TObj *GRABBED_OBJECT;
extern unsigned short PAD_PRESSED;
extern int GAME;
extern unsigned char GAME_PLAYER_MODE;
extern unsigned short JOYPAD_STATE;
extern unsigned short BUTTON_MASK_B;
extern char PLAYER_CLIMB_OBJECT_ANIM[];
extern void AnimJump(TObj *, int);
extern void playerClimbFollowObject(TObj *);
extern void PlayerSetAnimIfChanged(TObj *, int);
extern int AnimAdvance(TObj *);
extern void SfxPlay2(int, int);
extern void playerClimbJumpOff(TObj *);

/* Steps 0x23 and 0x2F of the player: climbs an object such as a pole, changes side or jumps off. */
void func_8010C494(TObj *o)
{
    volatile unsigned short *pad;
    int t;
    Fix16 *h;
    int v;
    PLAYER_EXT->b7 = o->animFrame;
    switch (o->state) {
    case 0:
        o->wb6 = -0x420;
        PLAYER_EXT->w0e = 0;
        PLAYER_EXT->w02 = 0x10;
        o->wb2 = GRABBED_OBJECT->box1;
        OB(o, 0xa9) = 1;
        o->animFrame &= 1;
        PLAYER_EXT->b8 = 0;
        PLAYER_EXT->b9 = 0;
        PLAYER_EXT->w0c = 0;
        PLAYER_EXT->w2e = 0xffff;
        PLAYER_EXT->w28 = 0xffff;
        PLAYER_EXT->w2a = 0xffff;
        o->velH = GRABBED_OBJECT->h->p.whole - o->h->p.whole;
        o->velV = GRABBED_OBJECT->y.p.whole - o->y.p.whole;
        o->wb0 = 0;
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        o->velX = o->wb8;
        o->h->p.whole = GRABBED_OBJECT->h->p.whole + o->wb8;
        o->y.p.whole = GRABBED_OBJECT->y.p.whole + o->wba + 8;
        o->anim = PLAYER_CLIMB_OBJECT_ANIM;
        AnimJump(o, 0);
        o->timer = 10;
        o->state++;
    case 1:
        playerClimbFollowObject(o);
        if (--o->timer == 0)
            o->state = 2;
        break;
    case 2:
        if (GRABBED_OBJECT->type == 0x35)
            goto up;
        pad = &PAD_PRESSED;
        if (*pad & 0x1000) {
            PlayerSetAnimIfChanged(o, 0x26);
            AnimAdvance(o);
            if (o->b9e != 0xc)
                o->y.raw -= 0x18000;
        } else if (*pad & 0x4000) {
        up:
            PlayerSetAnimIfChanged(o, 0x27);
            AnimAdvance(o);
            o->y.raw += 0x28000;
        }
        if (*(unsigned short *)o->anim == 0x10c)
            *(signed char *)&o->b0f = 1;
        else
            *(signed char *)&o->b0f = -8;
        playerClimbFollowObject(o);
        if (GAME == 0x30000)
            break;
        if (o->animFrame & 1)
            t = JOYPAD_STATE & 0x8000;
        else
            t = JOYPAD_STATE & 0x2000;
        if (t) {
            SfxPlay2(0x1e, 8);
            PLAYER_EXT->w2e = 0xff;
            PlayerSetAnimIfChanged(o, 0x38);
            o->state = 3;
        }
        break;
    case 3:
        if (AnimAdvance(o)) {
            h = o->h;
            v = h->p.whole;
            if (o->animFrame & 1)
                t = v - 0xc;
            else
                t = v + 0xc;
            h->p.whole = t;
            o->anim = PLAYER_CLIMB_OBJECT_ANIM;
            o->animFrame ^= 1;
            AnimJump(o, 0);
            o->timer = 10;
            o->state = 1;
        }
        break;
    default:
        return;
    }
    if (JOYPAD_STATE & BUTTON_MASK_B) {
        playerClimbJumpOff(o);
    }
}
#elif defined(VERSION_BETA_980203)
// Beta version of PAL x000 8010CA18 (playerStepClimbObject.c): SCUS_94236 C of src/playerStepClimbObject.c (playerStepClimbObject, twin score 0.927), edited (tools/jp_autofix.py edits) [-O2 -G0] (tools/demo_sweep.py)
#include "TOBJ.H"
typedef struct {
    char pad0[2];
    short w02;
    char pad4[3];
    unsigned char b7;
    unsigned char b8;
    unsigned char b9;
    char pada[2];
    short w0c;
    short w0e;
    char pad10[0x18];
    unsigned short w28;
    unsigned short w2a;
    char pad2c[2];
    unsigned short w2e;
} G330;
#define OB(o, n) (((unsigned char *)(o))[n])
extern G330 *PLAYER_EXT;
extern TObj *GRABBED_OBJECT;
extern unsigned short PAD_PRESSED;
extern int GAME;
extern unsigned char GAME_PLAYER_MODE;
extern unsigned short JOYPAD_STATE;
extern unsigned short BUTTON_MASK_B;
extern char PLAYER_CLIMB_OBJECT_ANIM[];
extern void AnimJump(TObj *, int);
extern void playerClimbFollowObject(TObj *);
extern void PlayerSetAnimIfChanged(TObj *, int);
extern int AnimAdvance(TObj *);
extern void SfxPlay2(int, int);
extern void playerClimbJumpOff(TObj *);

/* Steps 0x23 and 0x2F of the player: climbs an object such as a pole, changes side or jumps off. */
void playerStepClimbObject(TObj *o)
{
    volatile unsigned short *pad;
    int t;
    Fix16 *h;
    int v;
    PLAYER_EXT->b7 = o->animFrame;
    switch (o->state) {
    case 0:
        o->wb6 = -0x420;
        PLAYER_EXT->w0e = 0;
        PLAYER_EXT->w02 = 0x10;
        o->wb2 = GRABBED_OBJECT->box1;
        OB(o, 0xa9) = 1;
        o->animFrame &= 1;
        PLAYER_EXT->b8 = 0;
        PLAYER_EXT->b9 = 0;
        PLAYER_EXT->w0c = 0;
        PLAYER_EXT->w2e = 0xffff;
        PLAYER_EXT->w28 = 0xffff;
        PLAYER_EXT->w2a = 0xffff;
        o->velH = GRABBED_OBJECT->h->p.whole - o->h->p.whole;
        o->velV = GRABBED_OBJECT->y.p.whole - o->y.p.whole;
        o->wb0 = 0;
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        o->velX = o->wb8;
        o->h->p.whole = GRABBED_OBJECT->h->p.whole + o->wb8;
        o->y.p.whole = GRABBED_OBJECT->y.p.whole + o->wba + 8;
        o->anim = PLAYER_CLIMB_OBJECT_ANIM;
        AnimJump(o, 0);
        o->timer = 10;
        o->state++;
    case 1:
        playerClimbFollowObject(o);
        if (--o->timer == 0)
            o->state = 2;
        break;
    case 2:
        if (GRABBED_OBJECT->type == 0x35)
            goto up;
        pad = &PAD_PRESSED;
        if (*pad & 0x10) {
            PlayerSetAnimIfChanged(o, 0x26);
            AnimAdvance(o);
            if (o->b9e != 0xc)
                o->y.raw -= 0x18000;
        } else if (*pad & 0x40) {
        up:
            PlayerSetAnimIfChanged(o, 0x27);
            AnimAdvance(o);
            o->y.raw += 0x28000;
        }
        if (*(unsigned short *)o->anim == 0x10c)
            *(signed char *)&o->b0f = 1;
        else
            *(signed char *)&o->b0f = -8;
        playerClimbFollowObject(o);
        if (GAME == 0x30000)
            break;
        if (o->animFrame & 1)
            t = JOYPAD_STATE & 0x80;
        else
            t = JOYPAD_STATE & 0x20;
        if (t) {
            SfxPlay2(0x1e, 8);
            PLAYER_EXT->w2e = 0xff;
            PlayerSetAnimIfChanged(o, 0x38);
            o->state = 3;
        }
        break;
    case 3:
        if (AnimAdvance(o)) {
            h = o->h;
            v = h->p.whole;
            if (o->animFrame & 1)
                t = v - 0xc;
            else
                t = v + 0xc;
            h->p.whole = t;
            o->anim = PLAYER_CLIMB_OBJECT_ANIM;
            o->animFrame ^= 1;
            AnimJump(o, 0);
            o->timer = 10;
            o->state = 1;
        }
        break;
    default:
        return;
    }
    if (JOYPAD_STATE & BUTTON_MASK_B) {
        playerClimbJumpOff(o);
    }
}
#else
#include "TOBJ.H"
typedef struct {
    char pad0[2];
    short w02;
    char pad4[3];
    unsigned char b7;
    unsigned char b8;
    unsigned char b9;
    char pada[2];
    short w0c;
    short w0e;
    char pad10[0x18];
    unsigned short w28;
    unsigned short w2a;
    char pad2c[2];
    unsigned short w2e;
} G330;
#define OB(o, n) (((unsigned char *)(o))[n])
extern G330 *PLAYER_EXT;
extern TObj *GRABBED_OBJECT;
extern unsigned short PAD_PRESSED;
extern int GAME;
extern unsigned char GAME_PLAYER_MODE;
extern unsigned short JOYPAD_STATE;
extern unsigned short BUTTON_MASK_B;
extern char PLAYER_CLIMB_OBJECT_ANIM[];
extern void AnimJump(TObj *, int);
extern void playerClimbFollowObject(TObj *);
extern void PlayerSetAnimIfChanged(TObj *, int);
extern int AnimAdvance(TObj *);
extern void SfxPlay2(int, int);
extern void playerClimbJumpOff(TObj *);

/* Steps 0x23 and 0x2F of the player: climbs an object such as a pole, changes side or jumps off. */
void playerStepClimbObject(TObj *o)
{
    volatile unsigned short *pad;
    int t;
    Fix16 *h;
    int v;
    PLAYER_EXT->b7 = o->animFrame;
    switch (o->state) {
    case 0:
        o->wb6 = -0x420;
        PLAYER_EXT->w0e = 0;
        PLAYER_EXT->w02 = 0x10;
        o->wb2 = GRABBED_OBJECT->box1;
        OB(o, 0xa9) = 1;
        o->animFrame &= 1;
        PLAYER_EXT->b8 = 0;
        PLAYER_EXT->b9 = 0;
        PLAYER_EXT->w0c = 0;
        PLAYER_EXT->w2e = 0xffff;
        PLAYER_EXT->w28 = 0xffff;
        PLAYER_EXT->w2a = 0xffff;
        o->velH = GRABBED_OBJECT->h->p.whole - o->h->p.whole;
        o->velV = GRABBED_OBJECT->y.p.whole - o->y.p.whole;
        o->wb0 = 0;
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        o->velX = o->wb8;
        o->h->p.whole = GRABBED_OBJECT->h->p.whole + o->wb8;
        o->y.p.whole = GRABBED_OBJECT->y.p.whole + o->wba + 8;
        o->anim = PLAYER_CLIMB_OBJECT_ANIM;
        AnimJump(o, 0);
        o->timer = 10;
        o->state++;
    case 1:
        playerClimbFollowObject(o);
        if (--o->timer == 0)
            o->state = 2;
        break;
    case 2:
        if (GRABBED_OBJECT->type == 0x35)
            goto up;
        pad = &PAD_PRESSED;
        if (*pad & 0x10) {
            PlayerSetAnimIfChanged(o, 0x26);
            AnimAdvance(o);
            if (o->b9e != 0xc)
                o->y.raw -= 0x18000;
        } else if (*pad & 0x40) {
        up:
            PlayerSetAnimIfChanged(o, 0x27);
            AnimAdvance(o);
            o->y.raw += 0x28000;
        }
        if (*(unsigned short *)o->anim == 0xda)
            *(signed char *)&o->b0f = 1;
        else
            *(signed char *)&o->b0f = -8;
        playerClimbFollowObject(o);
        if (GAME == 0x30000)
            break;
        if (o->animFrame & 1)
            t = JOYPAD_STATE & 0x80;
        else
            t = JOYPAD_STATE & 0x20;
        if (t) {
            SfxPlay2(0x1e, 8);
            PLAYER_EXT->w2e = 0xff;
            PlayerSetAnimIfChanged(o, 0x38);
            o->state = 3;
        }
        break;
    case 3:
        if (AnimAdvance(o)) {
            h = o->h;
            v = h->p.whole;
            if (o->animFrame & 1)
                t = v - 0xc;
            else
                t = v + 0xc;
            h->p.whole = t;
            o->anim = PLAYER_CLIMB_OBJECT_ANIM;
            o->animFrame ^= 1;
            AnimJump(o, 0);
            o->timer = 10;
            o->state = 1;
        }
        break;
    default:
        return;
    }
    if (JOYPAD_STATE & BUTTON_MASK_B) {
        GAME_PLAYER_MODE = 0;
        playerClimbJumpOff(o);
    }
}
#endif
