// FUNC 80134e5c 3248 X000
// MATCHING 80134e5c 3248
// VERSION SLPS_01144 x00 80133618 3072
#if defined(VERSION_SLPS_01144)
#include "gcd.h"
#include "player.h"
#include "TOBJ.H"
#include "gamestate.h"
typedef struct { char pad[0x4c]; short w4c; short w4e; } C4C;
typedef struct { short p0, x, p4, y, p8, z; } Pos;
extern unsigned char GAME_PLAYER_HEALTH[];
#define GAME_PLAYER_HEALTH GAME_PLAYER_HEALTH[0]
extern unsigned char D_8009C93F_[];
#define D_8009C93F D_8009C93F_[0]
extern unsigned char D_8009C93B_[];
#define D_8009C93B D_8009C93B_[0]
extern unsigned char GVARS_PLAYER_LANDED[];
#define GVARS_PLAYER_LANDED GVARS_PLAYER_LANDED[0]
extern unsigned char GAME_FADE_SCREEN_CONTROL[];
#define GAME_FADE_SCREEN_CONTROL GAME_FADE_SCREEN_CONTROL[0]
extern signed char GAME_PLAYER_MODE[];
#define GAME_PLAYER_MODE GAME_PLAYER_MODE[0]
extern void *HOODED_OLD_MAN_ANIMS[], *D_8013B2D0[], *D_8013B2D4[], *D_8013B2D8[], *D_8013B2DC[], *D_8013B2E0[], *D_8013B2EC[];
extern void *D_1F8002D4;
extern char MOVE_TABLE_0[];
extern char D_801393EC[];
extern char D_80139434[];
extern char D_8013947C[];
extern char D_8013953C[];
extern char D_8013955C[];
extern char D_8013957C[];
extern char D_80139614[];
extern char D_8013963C[];
static char D_80139678[40] = {
    0x16, 0, 0, 0, 2, 0, 0, 0, 0x1b, 0, 0, 0, 0x11, 0, 0, 0,
    6, 0, 0x10, 0, 8, 0, 0, 0, 0x12, 0, 0, 0, 3, 0, 0, 0,
    0x1c,
};
static short *D_801396A0[9] = {
    (short *)D_801393EC, (short *)D_80139434, (short *)D_8013947C, (short *)D_8013953C,
    (short *)D_8013955C, (short *)D_8013957C, (short *)D_80139614, (short *)D_8013963C,
    (short *)D_80139678,
};
extern unsigned short BUTTON_MASK_A, JOYPAD_STATE;
extern unsigned char PLAYER_STEP[];
#define PLAYER_STEP PLAYER_STEP[0]
extern unsigned char PLAYER_SUBSTATE[];
#define PLAYER_SUBSTATE PLAYER_SUBSTATE[0]
extern unsigned char PLAYER_STATE[];
#define PLAYER_STATE PLAYER_STATE[0]
extern int GAME_AREA00_EVENT_CONTROL[];
#define GAME_AREA00_EVENT_CONTROL GAME_AREA00_EVENT_CONTROL[0]
extern unsigned char MOVIE_ID[];
#define MOVIE_ID MOVIE_ID[0]
extern unsigned char MOVIE_PLAY_STATE[];
#define MOVIE_PLAY_STATE MOVIE_PLAY_STATE[0]
extern short DRAW_FROZEN[];
#define DRAW_FROZEN DRAW_FROZEN[0]
extern short D_800A60EA_[];
#define D_800A60EA D_800A60EA_[0]
extern short PLAYER_ANIM_FRAME[];
#define PLAYER_ANIM_FRAME PLAYER_ANIM_FRAME[0]
extern C4C *TASK_C;
extern short D_8009CD94_[];
#define D_8009CD94 D_8009CD94_[0]
extern short D_8009CDA0_[];
#define D_8009CDA0 D_8009CDA0_[0]
extern short D_8009CD96_[];
#define D_8009CD96 D_8009CD96_[0]
extern short D_800A60D2_[];
#define D_800A60D2 D_800A60D2_[0]
extern short PLAYER_HEALTH[];
#define PLAYER_HEALTH PLAYER_HEALTH[0]
extern short GetClut(int, int);
extern void AnimLoadDuration(TObj *);
extern void applyAnimVelocityX(TObj *, unsigned short);
extern void applyAnimVelocityY(TObj *, int);
extern int showMessageBox(int, int, int, int);
extern void setEventStarted(int, int, int);
extern void setEventComplete(int, int);
extern void stopBgm(int);
extern void ThreadCreate(int, void *);
extern void moviePlayerTask();
extern void startAreaBgm(void);
extern void dispatchAreaItemUpdate(TObj *, Pos *, int);
extern void addItemToInventory(int, int, int);
extern void playSFX(int);
extern int ObjCullRegister(TObj *);
extern void AnimAdvance(TObj *);
extern void freeObjectLayer2(TObj *);

/* Handler of the old man with white hair, who talks to the player and starts and completes his event. */
void func_80133618(TObj *o)
{
    short *e;
    Pos s;

    switch (o->b04) {
    case 0:
        if (GCD.bcda5 != 0xff) {
            D_8009C93F = 1;
            switch (GCD.bd0a4) {
            case 0:
                o->wb4 = 0;
                break;
            case 1 ... 3:
                o->wb4 = 1;
                break;
            case 4:
                o->wb4 = 2;
                break;
            }
        } else if (GCD.bcdad != 0xff) {
            D_8009C93F = 1;
            switch (GCD.bd0a4) {
            case 0:
                o->wb4 = 3;
                break;
            case 1 ... 3:
                o->wb4 = 4;
                break;
            case 4:
                o->wb4 = 5;
                break;
            }
        } else {
            o->wb4 = 6;
        }
        o->active = 2;
        o->w1e = 1;
        o->wb6 = 0;
        o->b0d = 1;
        o->w08 = GetClut(0xc0, 0x1e0);
        {
            int d = (int)D_1F8002D4;
            void *a = HOODED_OLD_MAN_ANIMS[0];
            o->d3c = d;
            o->anim = a;
        }
        AnimLoadDuration(o);
        o->b0a = 0;
        o->b0f = 0;
        o->animFrame = 0;
        o->movetab = MOVE_TABLE_0;
        o->timer = 0;
        o->step = 0;
        o->b04++;
        break;
    case 1:
        e = D_801396A0[(unsigned short)o->wb4];
        e += (unsigned short)o->wb6 * 2;
        switch (e[0]) {
        case 0:
            break;
        case 1:
            if (o->timer == 0) {
                o->timer = e[1];
            } else if (--o->timer == 0) {
                o->wb6++;
            }
            break;
        case 2:
            switch (o->step) {
            case 0:
                o->anim = D_8013B2DC[0];
                AnimLoadDuration(o);
                o->h->raw = 0x880000;
                o->y.raw = -0x3c0000;
                o->step++;
                break;
            case 1:
                if ((unsigned short)((*(Fix16 **)&PLAYER.obj.h)->p.whole - o->h->p.whole + 32) >= 64) break;
                if (!(JOYPAD_STATE & *(unsigned short *)0x1F8003C8)) break;
                if (PLAYER.obj.b69 == 0) break;
                if (PLAYER_STATE != 1) break;
                if ((*(Fix16 **)&PLAYER.obj.h)->p.whole - o->h->p.whole > 0) o->animFrame = 0;
                else o->animFrame = 1;
                GAME_PLAYER_MODE = 0;
                D_8009C93F = 1;
                o->anim = D_8013B2E0[0];
                AnimLoadDuration(o);
                o->w22 = 60;
                o->step++;
                break;
            case 2:
                if (--o->w22 == 0) o->wb6++;
                break;
            }
            break;
        case 3:
            if ((unsigned short)((*(Fix16 **)&PLAYER.obj.h)->p.whole - o->h->p.whole + 32) >= 64) break;
            if (!(JOYPAD_STATE & *(unsigned short *)0x1F8003C8)) break;
            if (PLAYER.obj.b69 == 0) break;
            if (PLAYER_STATE != 1) break;
            if ((*(Fix16 **)&PLAYER.obj.h)->p.whole - o->h->p.whole > 0) o->animFrame = 0;
            else o->animFrame = 1;
            GAME_PLAYER_MODE = 0;
            D_8009C93F = 1;
            o->wb6++;
            break;
        case 4:
            switch (o->step) {
            case 0:
                o->anim = D_8013B2D0[0];
                AnimLoadDuration(o);
                o->step++;
            case 1:
                if (o->h->p.whole < 40) o->animFrame = 0;
                if (o->h->p.whole >= 161) o->animFrame = 1;
                applyAnimVelocityX(o, o->animFrame);
                {
                    Fix16 *p = (*(Fix16 **)&PLAYER.obj.h);
                    if (p->p.whole >= 180) break;
                    p->p.whole = 180;
                }
                PLAYER_STATE = 5;
                PLAYER_SUBSTATE = 0;
                PLAYER_STEP = 0;
                GVARS_PLAYER_LANDED = 1;
                GAME_AREA00_EVENT_CONTROL |= 0x10;
                o->step = 0;
                o->wb6++;
                break;
            }
            break;
        case 5:
            switch (o->step) {
            case 0:
                if (o->animFrame == 0) {
                    o->step = 2;
                    break;
                }
                o->anim = D_8013B2EC[0];
                AnimLoadDuration(o);
                o->w22 = 21;
                o->step++;
                break;
            case 1:
                if (--o->w22 == 0) {
                    o->animFrame = 0;
                    o->step++;
                }
                break;
            case 2:
                applyAnimVelocityX(o, o->animFrame);
                if (o->h->p.whole >= 121) {
                    o->step = 0;
                    o->wb6++;
                }
                break;
            }
            break;
        case 6:
            o->anim = D_8013B2D4[0];
            AnimLoadDuration(o);
        case 7:
            o->d90 = showMessageBox(1, e[1], 120, 156);
            o->wb6++;
            break;
        case 8:
            if (((unsigned char *)o->d90)[4] < 2) break;
            o->anim = HOODED_OLD_MAN_ANIMS[0];
            AnimLoadDuration(o);
            ((unsigned char *)o->d90)[4]++;
            o->wb6++;
            break;
        case 9:
            setEventStarted(e[1], 0, 0);
            o->wb6++;
            break;
        case 10:
            setEventComplete(e[1], 0);
            o->wb6++;
            break;
        case 11:
            GAME_FADE_SCREEN_CONTROL = 3;
            o->wb6++;
            break;
        case 12:
            if (GAME_FADE_SCREEN_CONTROL == 1) o->wb6++;
            break;
        case 13:
            GAME_FADE_SCREEN_CONTROL = 4;
            o->wb6++;
            break;
        case 14:
            if (GAME_FADE_SCREEN_CONTROL == 0) o->wb6++;
            break;
        case 15:
            MOVIE_PLAY_STATE = 1;
            MOVIE_ID = 3;
            DRAW_FROZEN = 2;
            stopBgm(0);
            ThreadCreate(1, moviePlayerTask);
            o->wb6++;
            break;
        case 16:
            startAreaBgm();
            o->wb6++;
            break;
        case 17:
            PLAYER_STATE = 5;
            PLAYER_SUBSTATE = 0;
            PLAYER_STEP = 0;
            {
                short t = (*(Fix16 **)&PLAYER.obj.h)->p.whole > o->h->p.whole;
                D_8009C93F = 1;
                PLAYER_ANIM_FRAME = t;
            }
            o->wb6++;
            break;
        case 18:
            D_800A60EA = 0;
            PLAYER_STATE = 1;
            PLAYER_SUBSTATE = 0;
            PLAYER_STEP = 0;
            D_8009C93F = 0;
            o->wb6++;
            break;
        case 19:
            PLAYER_STATE = 5;
            PLAYER_SUBSTATE = 3;
            PLAYER_STEP = 0;
            o->wb6++;
            break;
        case 20:
            {
                C4C *c = TASK_C;
                D_8009CD96 = 2;
                D_8009CDA0 = 1;
                D_8009CD94 = 0;
                c->w4c = 7;
                c->w4e = 0;
            }
            o->wb6++;
            break;
        case 21:
            {
                unsigned char *q = (unsigned char *)o->d94;
                q[5] = 1;
                q[6] = 0;
            }
            o->wb6++;
            break;
        case 22:
            {
                unsigned char *q = (unsigned char *)o->d94;
                q[5] = 6;
                q[6] = 0;
            }
            o->wb6++;
            break;
        case 23:
            switch (o->step) {
            case 0:
                o->animFrame = 1;
                o->anim = D_8013B2D0[0];
                AnimLoadDuration(o);
                o->movetab = MOVE_TABLE_0;
                o->step++;
            case 1:
                applyAnimVelocityY(o, 0);
                if (o->y.p.whole < -51) break;
                o->step++;
                break;
            case 2:
                applyAnimVelocityX(o, o->animFrame);
                if (o->h->p.whole < 110) {
                    o->anim = D_8013B2D8[0];
                    AnimLoadDuration(o);
                    D_8009C93B = 1;
                    o->w22 = 60;
                    o->step++;
                }
                break;
            case 3:
                if (--o->w22 == 0) {
                    o->step = 0;
                    o->wb6++;
                }
                break;
            }
            break;
        case 24:
            switch (o->step) {
            case 0:
                o->animFrame = 1;
                o->anim = D_8013B2D8[0];
                AnimLoadDuration(o);
                o->w22 = 60;
                o->step++;
                break;
            case 1:
                if (--o->w22 == 0) {
                    s.x = o->h->p.whole;
                    s.y = o->y.p.whole;
                    s.z = o->d->p.whole;
                    dispatchAreaItemUpdate(o, &s, 0);
                    o->animFrame = 1;
                    o->step++;
                }
                break;
            case 2:
                applyAnimVelocityX(o, 0);
                if ((unsigned short)((*(unsigned short*)&PLAYER.obj.a.p.whole) - o->h->p.whole) < 32) o->step++;
                break;
            case 3:
                if (--o->y.p.whole < -56) {
                    o->step = 0;
                    o->animFrame = 0;
                    o->wb6++;
                }
                break;
            }
            break;
        case 25:
            addItemToInventory(6, 1, 1);
            o->wb6++;
            break;
        case 26:
            ((unsigned char *)&GCD)[0xa3] = 0xff;   /* (JP: GCD + 0xA3 by the retail store, PAL writes bcdad) */
            o->wb6++;
            break;
        case 27:
            o->wb6++;
            o->wb8 = o->wb6;
            break;
        case 28:
            o->wb6 = o->wb8;
            break;
        }
        if (ObjCullRegister(o)) AnimAdvance(o);
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
#else
#include "gcd.h"
#include "player.h"
#include "TOBJ.H"
#include "gamestate.h"
typedef struct { char pad[0x4c]; short w4c; short w4e; } C4C;
typedef struct { short p0, x, p4, y, p8, z; } Pos;
extern unsigned char GAME_PLAYER_HEALTH[];
#define GAME_PLAYER_HEALTH GAME_PLAYER_HEALTH[0]
extern unsigned char D_8009C93F_[];
#define D_8009C93F D_8009C93F_[0]
extern unsigned char D_8009C93B_[];
#define D_8009C93B D_8009C93B_[0]
extern unsigned char GVARS_PLAYER_LANDED[];
#define GVARS_PLAYER_LANDED GVARS_PLAYER_LANDED[0]
extern unsigned char GAME_FADE_SCREEN_CONTROL[];
#define GAME_FADE_SCREEN_CONTROL GAME_FADE_SCREEN_CONTROL[0]
extern signed char GAME_PLAYER_MODE[];
#define GAME_PLAYER_MODE GAME_PLAYER_MODE[0]
extern void *HOODED_OLD_MAN_ANIMS[], *D_8013B2D0[], *D_8013B2D4[], *D_8013B2D8[], *D_8013B2DC[], *D_8013B2E0[], *D_8013B2EC[];
extern void *D_1F8002D4;
extern char MOVE_TABLE_0[];
extern char D_801393EC[];
extern char D_80139434[];
extern char D_8013947C[];
extern char D_8013953C[];
extern char D_8013955C[];
extern char D_8013957C[];
extern char D_80139614[];
extern char D_8013963C[];
static char D_80139678[40] = {
    0x16, 0, 0, 0, 2, 0, 0, 0, 0x1b, 0, 0, 0, 0x11, 0, 0, 0,
    6, 0, 0x10, 0, 8, 0, 0, 0, 0x12, 0, 0, 0, 3, 0, 0, 0,
    0x1c,
};
static short *D_801396A0[9] = {
    (short *)D_801393EC, (short *)D_80139434, (short *)D_8013947C, (short *)D_8013953C,
    (short *)D_8013955C, (short *)D_8013957C, (short *)D_80139614, (short *)D_8013963C,
    (short *)D_80139678,
};
extern unsigned short BUTTON_MASK_A, JOYPAD_STATE;
extern unsigned char PLAYER_STEP[];
#define PLAYER_STEP PLAYER_STEP[0]
extern unsigned char PLAYER_SUBSTATE[];
#define PLAYER_SUBSTATE PLAYER_SUBSTATE[0]
extern unsigned char PLAYER_STATE[];
#define PLAYER_STATE PLAYER_STATE[0]
extern int GAME_AREA00_EVENT_CONTROL[];
#define GAME_AREA00_EVENT_CONTROL GAME_AREA00_EVENT_CONTROL[0]
extern unsigned char MOVIE_ID[];
#define MOVIE_ID MOVIE_ID[0]
extern unsigned char MOVIE_PLAY_STATE[];
#define MOVIE_PLAY_STATE MOVIE_PLAY_STATE[0]
extern short DRAW_FROZEN[];
#define DRAW_FROZEN DRAW_FROZEN[0]
extern short D_800A60EA_[];
#define D_800A60EA D_800A60EA_[0]
extern short PLAYER_ANIM_FRAME[];
#define PLAYER_ANIM_FRAME PLAYER_ANIM_FRAME[0]
extern C4C *TASK_C;
extern short D_8009CD94_[];
#define D_8009CD94 D_8009CD94_[0]
extern short D_8009CDA0_[];
#define D_8009CDA0 D_8009CDA0_[0]
extern short D_8009CD96_[];
#define D_8009CD96 D_8009CD96_[0]
extern short D_800A60D2_[];
#define D_800A60D2 D_800A60D2_[0]
extern short PLAYER_HEALTH[];
#define PLAYER_HEALTH PLAYER_HEALTH[0]
extern short GetClut(int, int);
extern void AnimLoadDuration(TObj *);
extern void applyAnimVelocityX(TObj *, unsigned short);
extern void applyAnimVelocityY(TObj *, int);
extern int showMessageBox(int, int, int, int);
extern void setEventStarted(int, int, int);
extern void setEventComplete(int, int);
extern void stopBgm(int);
extern void ThreadCreate(int, void *);
extern void moviePlayerTask();
extern void startAreaBgm(void);
extern void dispatchAreaItemUpdate(TObj *, Pos *, int);
extern void addItemToInventory(int, int, int);
extern void playSFX(int);
extern int ObjCullRegister(TObj *);
extern void AnimAdvance(TObj *);
extern void freeObjectLayer2(TObj *);

/* Handler of the old man with white hair, who talks to the player and starts and completes his event. */
void updateHoodedOldMan(TObj *o)
{
    short *e;
    Pos s;

    switch (o->b04) {
    case 0:
        if (GCD.bcda5 != 0xff) {
            D_8009C93F = 1;
            switch (GCD.bd0a4) {
            case 0:
                o->wb4 = 0;
                break;
            case 1 ... 3:
                o->wb4 = 1;
                break;
            case 4:
                o->wb4 = 2;
                break;
            }
        } else if (GCD.bcdad != 0xff) {
            D_8009C93F = 1;
            switch (GCD.bd0a4) {
            case 0:
                o->wb4 = 3;
                break;
            case 1 ... 3:
                o->wb4 = 4;
                break;
            case 4:
                o->wb4 = 5;
                break;
            }
        } else if (GAME_PLAYER_HEALTH < GAME.playerMaxHealth) {
            o->wb4 = 7;
        } else {
            o->wb4 = 6;
        }
        o->active = 2;
        o->w1e = 1;
        o->wb6 = 0;
        o->b0d = 1;
        o->w08 = GetClut(0xc0, 0x1e0);
        {
            int d = (int)D_1F8002D4;
            void *a = HOODED_OLD_MAN_ANIMS[0];
            o->d3c = d;
            o->anim = a;
        }
        AnimLoadDuration(o);
        o->b0a = 0;
        o->b0f = 0;
        o->animFrame = 0;
        o->movetab = MOVE_TABLE_0;
        o->timer = 0;
        o->step = 0;
        o->b04++;
        break;
    case 1:
        e = D_801396A0[(unsigned short)o->wb4];
        e += (unsigned short)o->wb6 * 2;
        switch (e[0]) {
        case 0:
            break;
        case 1:
            if (o->timer == 0) {
                o->timer = e[1];
            } else if (--o->timer == 0) {
                o->wb6++;
            }
            break;
        case 2:
            switch (o->step) {
            case 0:
                o->anim = D_8013B2DC[0];
                AnimLoadDuration(o);
                o->h->raw = 0x880000;
                o->y.raw = -0x3c0000;
                o->step++;
                break;
            case 1:
                if (GAME_PLAYER_MODE == 3) break;
                if ((unsigned short)((*(Fix16 **)&PLAYER.obj.h)->p.whole - o->h->p.whole + 32) >= 64) break;
                if (!(JOYPAD_STATE & BUTTON_MASK_A)) break;
                if (PLAYER.obj.b69 == 0) break;
                if (PLAYER_STATE != 1) break;
                if ((*(Fix16 **)&PLAYER.obj.h)->p.whole - o->h->p.whole > 0) o->animFrame = 0;
                else o->animFrame = 1;
                PLAYER_STATE = 5;
                PLAYER_SUBSTATE = 0;
                PLAYER_STEP = 0;
                GAME_PLAYER_MODE = 0;
                D_8009C93F = 1;
                o->anim = D_8013B2E0[0];
                AnimLoadDuration(o);
                o->w22 = 60;
                o->step++;
                break;
            case 2:
                if (--o->w22 == 0) o->wb6++;
                break;
            }
            break;
        case 3:
            if (GAME_PLAYER_MODE == 3) break;
            if ((unsigned short)((*(Fix16 **)&PLAYER.obj.h)->p.whole - o->h->p.whole + 32) >= 64) break;
            if (!(JOYPAD_STATE & BUTTON_MASK_A)) break;
            if (PLAYER.obj.b69 == 0) break;
            if (PLAYER_STATE != 1) break;
            if ((*(Fix16 **)&PLAYER.obj.h)->p.whole - o->h->p.whole > 0) o->animFrame = 0;
            else o->animFrame = 1;
            PLAYER_STATE = 5;
            PLAYER_SUBSTATE = 0;
            PLAYER_STEP = 0;
            GAME_PLAYER_MODE = 0;
            D_8009C93F = 1;
            o->wb6++;
            break;
        case 4:
            switch (o->step) {
            case 0:
                o->anim = D_8013B2D0[0];
                AnimLoadDuration(o);
                o->step++;
            case 1:
                if (o->h->p.whole < 40) o->animFrame = 0;
                if (o->h->p.whole >= 161) o->animFrame = 1;
                applyAnimVelocityX(o, o->animFrame);
                {
                    Fix16 *p = (*(Fix16 **)&PLAYER.obj.h);
                    if (p->p.whole >= 180 && PLAYER_STATE != 1) break;
                    p->p.whole = 180;
                }
                PLAYER_STATE = 5;
                PLAYER_SUBSTATE = 0;
                PLAYER_STEP = 0;
                GVARS_PLAYER_LANDED = 1;
                GAME_AREA00_EVENT_CONTROL |= 0x10;
                o->step = 0;
                o->wb6++;
                break;
            }
            break;
        case 5:
            switch (o->step) {
            case 0:
                if (o->animFrame == 0) {
                    o->step = 2;
                    break;
                }
                o->anim = D_8013B2EC[0];
                AnimLoadDuration(o);
                o->w22 = 21;
                o->step++;
                break;
            case 1:
                if (--o->w22 == 0) {
                    o->animFrame = 0;
                    o->step++;
                }
                break;
            case 2:
                applyAnimVelocityX(o, o->animFrame);
                if (o->h->p.whole >= 121) {
                    o->step = 0;
                    o->wb6++;
                }
                break;
            }
            break;
        case 6:
            o->anim = D_8013B2D4[0];
            AnimLoadDuration(o);
        case 7:
            o->d90 = showMessageBox(1, e[1], 120, 156);
            o->wb6++;
            break;
        case 8:
            if (((unsigned char *)o->d90)[4] < 2) break;
            o->anim = HOODED_OLD_MAN_ANIMS[0];
            AnimLoadDuration(o);
            ((unsigned char *)o->d90)[4]++;
            o->wb6++;
            break;
        case 9:
            setEventStarted(e[1], 0, 0);
            o->wb6++;
            break;
        case 10:
            setEventComplete(e[1], 0);
            o->wb6++;
            break;
        case 11:
            GAME_FADE_SCREEN_CONTROL = 3;
            o->wb6++;
            break;
        case 12:
            if (GAME_FADE_SCREEN_CONTROL == 1) o->wb6++;
            break;
        case 13:
            GAME_FADE_SCREEN_CONTROL = 4;
            o->wb6++;
            break;
        case 14:
            if (GAME_FADE_SCREEN_CONTROL == 0) o->wb6++;
            break;
        case 15:
            MOVIE_PLAY_STATE = 1;
            MOVIE_ID = 3;
            DRAW_FROZEN = 2;
            stopBgm(0);
            ThreadCreate(1, moviePlayerTask);
            o->wb6++;
            break;
        case 16:
            startAreaBgm();
            o->wb6++;
            break;
        case 17:
            PLAYER_STATE = 5;
            PLAYER_SUBSTATE = 0;
            PLAYER_STEP = 0;
            {
                short t = (*(Fix16 **)&PLAYER.obj.h)->p.whole > o->h->p.whole;
                D_8009C93F = 1;
                PLAYER_ANIM_FRAME = t;
            }
            o->wb6++;
            break;
        case 18:
            D_800A60EA = 0;
            PLAYER_STATE = 1;
            PLAYER_SUBSTATE = 0;
            PLAYER_STEP = 0;
            D_8009C93F = 0;
            o->wb6++;
            break;
        case 19:
            PLAYER_STATE = 5;
            PLAYER_SUBSTATE = 3;
            PLAYER_STEP = 0;
            o->wb6++;
            break;
        case 20:
            {
                C4C *c = TASK_C;
                D_8009CD96 = 2;
                D_8009CDA0 = 1;
                D_8009CD94 = 0;
                c->w4c = 7;
                c->w4e = 0;
            }
            o->wb6++;
            break;
        case 21:
            {
                unsigned char *q = (unsigned char *)o->d94;
                q[5] = 1;
                q[6] = 0;
            }
            o->wb6++;
            break;
        case 22:
            {
                unsigned char *q = (unsigned char *)o->d94;
                q[5] = 6;
                q[6] = 0;
            }
            o->wb6++;
            break;
        case 23:
            switch (o->step) {
            case 0:
                o->animFrame = 1;
                o->anim = D_8013B2D0[0];
                AnimLoadDuration(o);
                o->movetab = MOVE_TABLE_0;
                o->step++;
            case 1:
                applyAnimVelocityY(o, 0);
                if (o->y.p.whole < -51) break;
                o->step++;
                break;
            case 2:
                applyAnimVelocityX(o, o->animFrame);
                if (o->h->p.whole < 110) {
                    o->anim = D_8013B2D8[0];
                    AnimLoadDuration(o);
                    D_8009C93B = 1;
                    o->w22 = 60;
                    o->step++;
                }
                break;
            case 3:
                if (--o->w22 == 0) {
                    o->step = 0;
                    o->wb6++;
                }
                break;
            }
            break;
        case 24:
            switch (o->step) {
            case 0:
                o->animFrame = 1;
                o->anim = D_8013B2D8[0];
                AnimLoadDuration(o);
                o->w22 = 60;
                o->step++;
                break;
            case 1:
                if (--o->w22 == 0) {
                    s.x = o->h->p.whole;
                    s.y = o->y.p.whole;
                    s.z = o->d->p.whole;
                    dispatchAreaItemUpdate(o, &s, 0);
                    o->animFrame = 1;
                    o->step++;
                }
                break;
            case 2:
                applyAnimVelocityX(o, 0);
                if ((unsigned short)((*(unsigned short*)&PLAYER.obj.a.p.whole) - o->h->p.whole) < 32) o->step++;
                break;
            case 3:
                if (--o->y.p.whole < -56) {
                    o->step = 0;
                    o->animFrame = 0;
                    o->wb6++;
                }
                break;
            }
            break;
        case 25:
            addItemToInventory(6, 1, 1);
            o->wb6++;
            break;
        case 26:
            {
                int v = GAME.playerMaxHealth;
                PLAYER_HEALTH = v;
                D_800A60D2 = v;
                GAME_PLAYER_HEALTH = v;
            }
            playSFX(10);
            o->wb6++;
            break;
        case 27:
            o->wb6++;
            o->wb8 = o->wb6;
            break;
        case 28:
            o->wb6 = o->wb8;
            break;
        }
        if (ObjCullRegister(o)) AnimAdvance(o);
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
#endif
