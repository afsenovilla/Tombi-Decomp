// FUNC 8013aab8 1112 X001
// MATCHING 8013aab8 1112
// VERSION SLPS_01144 x01 80138FD8 1096
#if defined(VERSION_SLPS_01144)
#include "gcd.h"
#include "gvars.h"
#include "TOBJ.H"
typedef struct {
    unsigned char active, visible, type, subtype, b04, step, state, substep;
    short w08;
    char p0a[0x1c - 0xa];
    TObj *p1c;
    char p20[0x24 - 0x20];
    short w24;
} O;
extern unsigned char PLAYER, PLAYER_STATE[], PLAYER_SUBSTATE[], PLAYER_STEP[];
extern short PLAYER_ANIM_FRAME;
extern unsigned char D_800A60A1;
extern unsigned short PLAYER_Y;
extern unsigned char D_800A60D6, D_800A60E2, D_800A60DA, D_800A60F8;
extern TObj *PLAYER_MESSAGE_BOX;
extern TObj *showMessageBox(int, int, int, int);
extern void addItemToInventory(int, int, int);
extern void setEventComplete(int, int);

/* Race event: conversation at the goal, with the prize if the player won or a new offer if they lost. */
void func_80138FD8(O *o)
{
    TObj *p = o->p1c;
    TObj *t;

    switch (o->step) {
    case 0:
        ((unsigned char*)&GCD.bcedf)[0] = 0;
        o->step++;
        if (PLAYER_STATE[0] != 1) break;
        break;
    case 1:
        if (!D_800A60A1) break;
        if ((unsigned short)(PLAYER_Y + 0x6d6) >= 6) break;
        if (((unsigned char*)&GCD.bcedf)[0] == 0) {
            PLAYER = 1;
            PLAYER_ANIM_FRAME = 1;
            PLAYER_STATE[0] = 5;
            PLAYER_SUBSTATE[0] = 0;
            PLAYER_STEP[0] = 0;
            D_800A60D6 = 0;
            D_800A60E2 = 0;
            D_800A60DA = 0;
            D_800A60F8 = 0;
            if (p->step != 5) {
                p->step = 5;
                p->state = 0;
            }
            ((unsigned char*)&GCD.bcedf)[0] = 1;
            o->step++;
        } else if (((unsigned char*)&GCD.bcedf)[0] == 0xfe) {
            PLAYER = 1;
            PLAYER_ANIM_FRAME = 1;
            PLAYER_STATE[0] = 5;
            PLAYER_SUBSTATE[0] = 0;
            PLAYER_STEP[0] = 0;
            D_800A60D6 = 0;
            D_800A60E2 = 0;
            D_800A60DA = 0;
            D_800A60F8 = 0;
            if (p->step != 5) {
                p->step = 5;
                p->state = 0;
            }
            o->step++;
        }
        break;
    case 2:
        switch (((unsigned char*)&GCD.bcedf)[0]) {
        case 0xfe:
            PLAYER_MESSAGE_BOX = showMessageBox(2, 0x1c, 0x80, 0x6c);
            o->step++;
            break;
        case 0xff:
            PLAYER_MESSAGE_BOX = showMessageBox(2, 0x1a, 0x80, 0x6c);
            o->step++;
            break;
        }
        break;
    case 3:
        switch (((unsigned char*)&GCD.bcedf)[0]) {
        case 0xfe:
            t = PLAYER_MESSAGE_BOX;
            if (t->b04 != 2) break;
            t->b04 = 3;
            PLAYER_MESSAGE_BOX = showMessageBox(2, 0x1d, 0x80, 0x6c);
            o->step++;
            break;
        case 0xff:
            t = PLAYER_MESSAGE_BOX;
            if (t->b04 != 2) break;
            t->b04 = 3;
            PLAYER_MESSAGE_BOX = showMessageBox(2, 0x1b, 0x80, 0x6c);
            o->step++;
            break;
        }
        break;
    case 4: {
        TObj *q = PLAYER_MESSAGE_BOX;
        if (q->b04 != 2) break;
        q->b04 = 3;
        p->subtype = 0;
        switch (((unsigned char*)&GCD.bcedf)[0]) {
        case 0xfe:
            p->step = 1;
            p->state = 0;
            o->w08 = 4;
            o->step = 6;
            break;
        case 0xff:
            p->animFrame = 0;
            p->step = 3;
            p->state = 0;
            addItemToInventory(0x66, 1, 1);
            setEventComplete(0xb5, 0);
            o->w08 = 0xb4;
            o->step = 5;
            break;
        }
        break;
    }
    case 5:
        if (--o->w08 > 0) break;
        o->w08 = 0x78;
        o->step++;
        break;
    case 6:
        if (--o->w08 > 0) break;
        ((unsigned char*)&GVARS.b3f)[0] = 0;
        ((unsigned char*)&GVARS.b3e)[0] = 0;
        ((unsigned char*)&GVARS.b42)[0] = 0;
        D_800A60F8 = 0;
        PLAYER_STATE[0] = 1;
        PLAYER_SUBSTATE[0] = 0;
        PLAYER_STEP[0] = 0;
        o->w24 = 0;
        switch (((unsigned char*)&GCD.bcedf)[0]) {
        case 0xfe:
            GCD.bcede = 0;
            ((unsigned char*)&GCD.bcedf)[0] = 0;
            GCD.bce59 = 2;
            o->step = 0;
            o->state = 0;
            break;
        case 0xff:
            ((unsigned char*)&GCD.bcedf)[0] = 0;
            o->b04 = 3;
            break;
        }
        break;
    }
}
#else
#include "gcd.h"
#include "gvars.h"
#include "TOBJ.H"
typedef struct {
    unsigned char active, visible, type, subtype, b04, step, state, substep;
    short w08;
    char p0a[0x1c - 0xa];
    TObj *p1c;
    char p20[0x24 - 0x20];
    short w24;
} O;
extern unsigned char PLAYER, PLAYER_STATE[], PLAYER_SUBSTATE[], PLAYER_STEP[];
extern short PLAYER_ANIM_FRAME;
extern unsigned char D_800A60A1;
extern unsigned short PLAYER_Y;
extern unsigned char D_800A60D6, D_800A60E2, D_800A60DA, D_800A60F8;
extern TObj *PLAYER_MESSAGE_BOX;
extern TObj *showMessageBox(int, int, int, int);
extern void addItemToInventory(int, int, int);
extern void setEventComplete(int, int);

/* Race event: conversation at the goal, with the prize if the player won or a new offer if they lost. */
void raceResult(O *o)
{
    TObj *p = o->p1c;
    TObj *t;

    switch (o->step) {
    case 0:
        ((unsigned char*)&GCD.bcedf)[0] = 0;
        o->step++;
        break;
    case 1:
        if (PLAYER_STATE[0] != 1) break;
        if (!D_800A60A1) break;
        if ((unsigned short)(PLAYER_Y + 0x6d6) >= 6) break;
        if (((unsigned char*)&GCD.bcedf)[0] == 0) {
            PLAYER = 1;
            PLAYER_ANIM_FRAME = 1;
            PLAYER_STATE[0] = 5;
            PLAYER_SUBSTATE[0] = 0;
            PLAYER_STEP[0] = 0;
            D_800A60D6 = 0;
            D_800A60E2 = 0;
            D_800A60DA = 0;
            D_800A60F8 = 0;
            if (p->step != 5) {
                p->step = 5;
                p->state = 0;
            }
            ((unsigned char*)&GCD.bcedf)[0] = 1;
            o->step++;
        } else if (((unsigned char*)&GCD.bcedf)[0] == 0xfe) {
            PLAYER = 1;
            PLAYER_ANIM_FRAME = 1;
            PLAYER_STATE[0] = 5;
            PLAYER_SUBSTATE[0] = 0;
            PLAYER_STEP[0] = 0;
            D_800A60D6 = 0;
            D_800A60E2 = 0;
            D_800A60DA = 0;
            D_800A60F8 = 0;
            if (p->step != 5) {
                p->step = 5;
                p->state = 0;
            }
            o->step++;
        }
        break;
    case 2:
        switch (((unsigned char*)&GCD.bcedf)[0]) {
        case 0xfe:
            PLAYER_MESSAGE_BOX = showMessageBox(2, 0x1c, 0x80, 0x6c);
            o->step++;
            break;
        case 0xff:
            PLAYER_MESSAGE_BOX = showMessageBox(2, 0x1a, 0x80, 0x6c);
            o->step++;
            break;
        }
        break;
    case 3:
        switch (((unsigned char*)&GCD.bcedf)[0]) {
        case 0xfe:
            t = PLAYER_MESSAGE_BOX;
            if (t->b04 != 2) break;
            t->b04 = 3;
            PLAYER_MESSAGE_BOX = showMessageBox(2, 0x1d, 0x80, 0x6c);
            o->step++;
            break;
        case 0xff:
            t = PLAYER_MESSAGE_BOX;
            if (t->b04 != 2) break;
            t->b04 = 3;
            PLAYER_MESSAGE_BOX = showMessageBox(2, 0x1b, 0x80, 0x6c);
            o->step++;
            break;
        }
        break;
    case 4: {
        TObj *q = PLAYER_MESSAGE_BOX;
        if (q->b04 != 2) break;
        q->b04 = 3;
        p->subtype = 0;
        switch (((unsigned char*)&GCD.bcedf)[0]) {
        case 0xfe:
            p->step = 1;
            p->state = 0;
            o->w08 = 4;
            o->step = 6;
            break;
        case 0xff:
            p->animFrame = 0;
            p->step = 3;
            p->state = 0;
            addItemToInventory(0x66, 1, 1);
            setEventComplete(0xb5, 0);
            o->w08 = 0xb4;
            o->step = 5;
            break;
        }
        break;
    }
    case 5:
        if (--o->w08 > 0) break;
        o->w08 = 0x78;
        o->step++;
        break;
    case 6:
        if (--o->w08 > 0) break;
        ((unsigned char*)&GVARS.b3f)[0] = 0;
        ((unsigned char*)&GVARS.b3e)[0] = 0;
        ((unsigned char*)&GVARS.b42)[0] = 0;
        D_800A60F8 = 0;
        PLAYER_STATE[0] = 1;
        PLAYER_SUBSTATE[0] = 0;
        PLAYER_STEP[0] = 0;
        o->w24 = 0;
        switch (((unsigned char*)&GCD.bcedf)[0]) {
        case 0xfe:
            GCD.bcede = 0;
            ((unsigned char*)&GCD.bcedf)[0] = 0;
            GCD.bce59 = 2;
            o->step = 0;
            o->state = 0;
            break;
        case 0xff:
            ((unsigned char*)&GCD.bcedf)[0] = 0;
            o->b04 = 3;
            break;
        }
        break;
    }
}
#endif
