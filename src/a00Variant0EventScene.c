// FUNC 801363e4 1704 X000
// MATCHING 801363e4 1704
// VERSION SLPS_01144 x00 80134AD8 1672
// probably: variant-0 scene: message boxes 7 (DAT_8009cebf) with the part anims A00_VARIANT0_SCENE_PART_ANIMS..148
#if defined(VERSION_SLPS_01144)
// probably: variant-0 scene: message boxes 7 (DAT_8009cebf) with the part anims A00_VARIANT0_SCENE_PART_ANIMS..148
#include "TOBJ.H"
typedef struct { char p0[9]; unsigned char b9; } P801363E4;
typedef struct { short s0, s2; } S801363E4;

extern unsigned char DAT_8009c93f;
extern unsigned char PLAYER_STATE[], PLAYER_SUBSTATE, PLAYER_STEP;
extern S801363E4 *PLAYER_H;
extern unsigned char DAT_800a60a1[], DAT_800a60a2[], DAT_800a60a3[], DAT_800a60d4;
extern short PLAYER_ANIM_FRAME, DAT_800a60b4, PLAYER_VEL_Y, DAT_800a60b8, DAT_800a60ba, DAT_800a60ea;
extern P801363E4 *PLAYER_EXT;
extern TObj *PLAYER_MESSAGE_BOX;
extern TObj *PLAYER_MESSAGE_BOXA[];
extern unsigned char DAT_8009cebf[];
extern int GAME_AREA00_EVENT_CONTROL;
extern short PLAYER_X, PLAYER_Y, PLAYER_Z;
extern int DAT_800a60c4;
extern unsigned short *PLAYER_ANIM;
extern unsigned char DAT_8009d009;
extern void *D_8013B140[];
extern void *A00_VARIANT0_SCENE_PART_ANIMS, *D_8013B134, *D_8013B138, *D_8013B13C,  *D_8013B148;
extern char A00_VARIANT0_SCENE_ITEM_ENTRY[];

extern void AnimLoadDuration(TObj *);
extern void AnimAdvance(TObj *);
extern TObj *showMessageBox(int, int, int, int);
extern void spawnFlashEffect(int, int, int, int);
extern void applyItemEffect(char *, Fix16 *, int, int, int);
extern void playSFX(int);
extern void addItemToInventory(int, int, int);

/* Scene with message boxes in area 0: holds the player, animates its parts and gives an item. */
void func_80134AD8(TObj *o)
{
    TObj *q = *(TObj **)&o->category;
    Fix16 v[3];

    switch (o->step) {
    case 0:
        DAT_8009c93f = 1;
        if (PLAYER_STATE[0] == 5) return;
        if (PLAYER_H->s2 > 0x130) PLAYER_H->s2 = 0x130;
        DAT_800a60a3[0] = 1;
        o->w08 = 100;
        PLAYER_ANIM_FRAME = 0;
        PLAYER_STATE[0] = 5;
        PLAYER_SUBSTATE = 0;
        PLAYER_STEP = 0;
        o->step++;
        break;
    case 1:
        if (DAT_800a60a1[0] == 0) return;
        if (--o->w08 != 0) return;
        PLAYER_ANIM_FRAME = 0;
        PLAYER_EXT->b9 = 5;
        DAT_800a60d4 = 1;
        DAT_800a60a1[0] = 0;
        DAT_800a60b4 = 0x220;
        PLAYER_STATE[0] = 6;
        DAT_800a60ea = 0;
        DAT_800a60b8 = 0;
        DAT_800a60ba = 0;
        PLAYER_VEL_Y = 0;
        PLAYER_SUBSTATE = 4;
        PLAYER_STEP = 0;
        o->step++;
        break;
    case 2:
        switch (o->state) {
        case 0:
            if (DAT_800a60a1[0] == 0) return;
            PLAYER_STATE[0] = 5;
            PLAYER_SUBSTATE = 0;
            PLAYER_STEP = 0;
            o->state++;
            break;
        case 1:
            if (PLAYER_H->s2 < 0x259) return;
            if (DAT_800a60a1[0] == 0) return;
            q->anim = D_8013B148;
            AnimLoadDuration(q);
            PLAYER_MESSAGE_BOX = showMessageBox(7, DAT_8009cebf[0], 0xd0, 0x6c);
            q->anim = D_8013B134;
            AnimLoadDuration(q);
            o->w08 = 0x30;
            o->state = 0;
            o->step++;
            break;
        }
        break;
    case 3:
        AnimAdvance(q);
        if (PLAYER_MESSAGE_BOXA[0]->b04 != 2) return;
        switch (DAT_8009cebf[0]) {
        case 0:
            switch (o->state) {
            case 0:
                o->w08 = 0x20;
                q->anim = D_8013B140[0];
                AnimLoadDuration(q);
                o->state++;
                break;
            case 1:
                q->h->p.whole++;
                if (--o->w08 != 0) return;
                PLAYER_STATE[0] = 6;
                PLAYER_SUBSTATE = 5;
                PLAYER_STEP = 0;
                PLAYER_EXT->b9 = 10;
                DAT_800a60b4 = -0x128;
                DAT_800a60a1[0] = 0;
                o->state++;
                break;
            case 2:
                if (DAT_800a60a1[0] == 0) return;
                PLAYER_STATE[0] = 6;
                PLAYER_SUBSTATE = 3;
                PLAYER_STEP = 0;
                spawnFlashEffect(0, PLAYER_X, (short)(PLAYER_Y - 8), PLAYER_Z);
                spawnFlashEffect(2, PLAYER_X, (short)(PLAYER_Y - 8), PLAYER_Z);
                DAT_800a60c4 = 0;
                o->w08 = 400;
                o->state++;
                break;
            case 3:
                if (--o->w08 != 0) return;
                PLAYER_MESSAGE_BOXA[0]->b04 = 3;
                DAT_8009cebf[0]++;
                PLAYER_MESSAGE_BOX = showMessageBox(7, DAT_8009cebf[0], 0x120, 0x6c);
                q->anim = D_8013B138;
                AnimLoadDuration(q);
                o->state = 0;
                break;
            }
            break;
        case 1:
            PLAYER_MESSAGE_BOXA[0]->b04 = 3;
            DAT_800a60a2[0] = 0;
            DAT_8009cebf[0]++;
            o->w08 = 0x78;
            v[0].p.whole = q->a.p.whole;
            v[1].p.whole = q->y.p.whole;
            v[2].p.whole = q->b.p.whole;
            q->anim = D_8013B13C;
            AnimLoadDuration(q);
            applyItemEffect(A00_VARIANT0_SCENE_ITEM_ENTRY, v, 0, 0, 1);
            o->step = 5;
            break;
        case 2:
            GAME_AREA00_EVENT_CONTROL |= 0x28;
            PLAYER_MESSAGE_BOXA[0]->b04 = 3;
            o->w08 = 2;
            q->anim = A00_VARIANT0_SCENE_PART_ANIMS;
            AnimLoadDuration(q);
            DAT_8009cebf[0] = 3;
            o->b04 = 3;
            break;
        }
        break;
    case 4:
        AnimAdvance(q);
        if (--o->w08 != 0) return;
        DAT_8009cebf[0]++;
        PLAYER_MESSAGE_BOX = showMessageBox(7, DAT_8009cebf[0], 0x120, 0x6c);
        q->anim = D_8013B138;
        AnimLoadDuration(q);
        o->step = 3;
        break;
    case 5:
        AnimAdvance(q);
        if (o->w08 == 0x32) {
            playSFX(9);
            DAT_8009d009 = 1;
            addItemToInventory(3, 1, 1);
        }
        if (--o->w08 != 0) return;
        PLAYER_MESSAGE_BOX = showMessageBox(7, DAT_8009cebf[0], 0x120, 0x6c);
        q->anim = D_8013B138;
        AnimLoadDuration(q);
        o->step = 3;
        break;
    }
}
#else
#include "TOBJ.H"
typedef struct { char p0[9]; unsigned char b9; } P801363E4;
typedef struct { short s0, s2; } S801363E4;

extern unsigned char DAT_8009c93f;
extern unsigned char PLAYER_STATE[], PLAYER_SUBSTATE, PLAYER_STEP;
extern S801363E4 *PLAYER_H;
extern unsigned char DAT_800a60a1[], DAT_800a60a2[], DAT_800a60a3[], DAT_800a60d4;
extern short PLAYER_ANIM_FRAME, DAT_800a60b4, PLAYER_VEL_Y, DAT_800a60b8, DAT_800a60ba, DAT_800a60ea;
extern P801363E4 *PLAYER_EXT;
extern TObj *PLAYER_MESSAGE_BOX;
extern unsigned char DAT_8009cebf[];
extern int GAME_AREA00_EVENT_CONTROL;
extern short PLAYER_X, PLAYER_Y, PLAYER_Z;
extern int DAT_800a60c4;
extern unsigned short *PLAYER_ANIM;
extern unsigned char DAT_8009d009;
extern void *D_8013B140[];
extern void *A00_VARIANT0_SCENE_PART_ANIMS, *D_8013B134, *D_8013B138, *D_8013B13C,  *D_8013B148;
extern char A00_VARIANT0_SCENE_ITEM_ENTRY[];

extern void AnimLoadDuration(TObj *);
extern void AnimAdvance(TObj *);
extern TObj *showMessageBox(int, int, int, int);
extern void spawnFlashEffect(int, int, int, int);
extern void startPadVibration(int, int, int, int);
extern void applyItemEffect(char *, Fix16 *, int, int, int);
extern void playSFX(int);
extern void addItemToInventory(int, int, int);

/* Scene with message boxes in area 0: holds the player, animates its parts and gives an item. */
void a00Variant0EventScene(TObj *o)
{
    TObj *q = *(TObj **)&o->category;
    Fix16 v[3];

    switch (o->step) {
    case 0:
        DAT_8009c93f = 1;
        if (PLAYER_STATE[0] == 5) return;
        if (PLAYER_H->s2 > 0x130) PLAYER_H->s2 = 0x130;
        DAT_800a60a3[0] = 1;
        o->w08 = 100;
        PLAYER_ANIM_FRAME = 0;
        PLAYER_STATE[0] = 5;
        PLAYER_SUBSTATE = 0;
        PLAYER_STEP = 0;
        o->step++;
        break;
    case 1:
        if (DAT_800a60a1[0] == 0) return;
        if (--o->w08 != 0) return;
        PLAYER_ANIM_FRAME = 0;
        PLAYER_EXT->b9 = 5;
        DAT_800a60d4 = 1;
        DAT_800a60a1[0] = 0;
        DAT_800a60b4 = 0x220;
        PLAYER_STATE[0] = 6;
        DAT_800a60ea = 0;
        DAT_800a60b8 = 0;
        DAT_800a60ba = 0;
        PLAYER_VEL_Y = 0;
        PLAYER_SUBSTATE = 4;
        PLAYER_STEP = 0;
        o->step++;
        break;
    case 2:
        switch (o->state) {
        case 0:
            if (DAT_800a60a1[0] == 0) return;
            PLAYER_STATE[0] = 5;
            PLAYER_SUBSTATE = 0;
            PLAYER_STEP = 0;
            o->state++;
            break;
        case 1:
            if (PLAYER_H->s2 < 0x259) return;
            if (DAT_800a60a1[0] == 0) return;
            q->anim = D_8013B148;
            AnimLoadDuration(q);
            PLAYER_MESSAGE_BOX = showMessageBox(7, DAT_8009cebf[0], 0xd0, 0x6c);
            q->anim = D_8013B134;
            AnimLoadDuration(q);
            o->w08 = 0x30;
            o->state = 0;
            o->step++;
            break;
        }
        break;
    case 3:
        AnimAdvance(q);
        if (PLAYER_MESSAGE_BOX->b04 != 2) return;
        switch (DAT_8009cebf[0]) {
        case 0:
            switch (o->state) {
            case 0:
                o->w08 = 0x20;
                q->anim = D_8013B140[0];
                AnimLoadDuration(q);
                o->state++;
                break;
            case 1:
                q->h->p.whole++;
                if (--o->w08 != 0) return;
                PLAYER_STATE[0] = 6;
                PLAYER_SUBSTATE = 5;
                PLAYER_STEP = 0;
                PLAYER_EXT->b9 = 10;
                DAT_800a60b4 = -0x128;
                DAT_800a60a1[0] = 0;
                o->state++;
                break;
            case 2:
                if (DAT_800a60a1[0] == 0) return;
                PLAYER_STATE[0] = 6;
                PLAYER_SUBSTATE = 3;
                PLAYER_STEP = 0;
                spawnFlashEffect(0, PLAYER_X, (short)(PLAYER_Y - 8), PLAYER_Z);
                spawnFlashEffect(2, PLAYER_X, (short)(PLAYER_Y - 8), PLAYER_Z);
                DAT_800a60c4 = 0;
                o->w08 = 400;
                o->state++;
                break;
            case 3:
                if (*PLAYER_ANIM == 0x3d) startPadVibration(0, 0, 0xff, 4);
                if (--o->w08 != 0) return;
                PLAYER_MESSAGE_BOX->b04 = 3;
                DAT_8009cebf[0]++;
                PLAYER_MESSAGE_BOX = showMessageBox(7, DAT_8009cebf[0], 0x120, 0x6c);
                q->anim = D_8013B138;
                AnimLoadDuration(q);
                o->state = 0;
                break;
            }
            break;
        case 1:
            PLAYER_MESSAGE_BOX->b04 = 3;
            DAT_800a60a2[0] = 0;
            DAT_8009cebf[0]++;
            o->w08 = 0x78;
            v[0].p.whole = q->a.p.whole;
            v[1].p.whole = q->y.p.whole;
            v[2].p.whole = q->b.p.whole;
            q->anim = D_8013B13C;
            AnimLoadDuration(q);
            applyItemEffect(A00_VARIANT0_SCENE_ITEM_ENTRY, v, 0, 0, 1);
            o->step = 5;
            break;
        case 2:
            GAME_AREA00_EVENT_CONTROL |= 0x28;
            PLAYER_MESSAGE_BOX->b04 = 3;
            o->w08 = 2;
            q->anim = A00_VARIANT0_SCENE_PART_ANIMS;
            AnimLoadDuration(q);
            DAT_8009cebf[0] = 3;
            o->b04 = 3;
            break;
        }
        break;
    case 4:
        AnimAdvance(q);
        if (--o->w08 != 0) return;
        DAT_8009cebf[0]++;
        PLAYER_MESSAGE_BOX = showMessageBox(7, DAT_8009cebf[0], 0x120, 0x6c);
        q->anim = D_8013B138;
        AnimLoadDuration(q);
        o->step = 3;
        break;
    case 5:
        AnimAdvance(q);
        if (o->w08 == 0x32) {
            playSFX(9);
            DAT_8009d009 = 1;
            addItemToInventory(3, 1, 1);
        }
        if (--o->w08 != 0) return;
        PLAYER_MESSAGE_BOX = showMessageBox(7, DAT_8009cebf[0], 0x120, 0x6c);
        q->anim = D_8013B138;
        AnimLoadDuration(q);
        o->step = 3;
        break;
    }
}
#endif
