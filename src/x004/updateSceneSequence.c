// FUNC 8012b438 2848 X004
// MATCHING 8012b438 2848
#include "gcd.h"
#include "TOBJ.H"
#include "gamestate.h"
typedef struct { short p0, x, p4, y, p8, z; } Pos;
extern unsigned char SCRIPT_FLAGS[];
extern unsigned char GAME_PLAYER_HEALTH[];
#define GAME_PLAYER_HEALTH GAME_PLAYER_HEALTH[0]
extern unsigned char D_8009C93F_[];
#define D_8009C93F D_8009C93F_[0]
extern unsigned char D_8009C93B_[];
#define D_8009C93B D_8009C93B_[0]
extern unsigned char D_8009C93A_[];
#define GVARS_PLAYER_LANDED D_8009C93A_[0]
extern unsigned char GAME_FADE_SCREEN_CONTROL[];
#define GAME_FADE_SCREEN_CONTROL GAME_FADE_SCREEN_CONTROL[0]
extern signed char GAME_PLAYER_MODE[];
#define GAME_PLAYER_MODE GAME_PLAYER_MODE[0]
extern void *D_80134DB4[], *D_80134DB8[], *D_80134DBC[], *D_80134DC0[];
extern void *D_1F8002D4_[];
#define D_1F8002D4 D_1F8002D4_[0]
extern char MOVE_TABLE_0[];
extern char D_801311E0[];
extern char D_80131230[];
extern char D_8013124C[];
extern char D_801312B4[];
extern char D_801312CC[];
static char D_8013133C[52] = {
    4, 0, 0, 0, 0x11, 0, 0, 0, 5, 0, 9, 0, 7, 0, 0, 0,
    0x17, 0, 0, 0, 0x19, 0, 0, 0, 0x12, 0, 0, 0, 4, 0, 0, 0,
    0x11, 0, 0, 0, 5, 0, 8, 0, 7, 0, 0, 0, 0x1a, 0, 0, 0,
    0x18,
};
static short *D_80131370[6] = {
    (short *)D_801311E0, (short *)D_80131230, (short *)D_8013124C, (short *)D_801312B4,
    (short *)D_801312CC, (short *)D_8013133C,
};
extern Fix16 *PLAYER_H;
extern unsigned short BUTTON_MASK_A, JOYPAD_STATE;
extern TObj PLAYER;
extern unsigned char PLAYER_STEP[];
#define PLAYER_STEP PLAYER_STEP[0]
extern unsigned char PLAYER_SUBSTATE[];
#define PLAYER_SUBSTATE PLAYER_SUBSTATE[0]
extern unsigned char PLAYER_STATE[];
#define PLAYER_STATE PLAYER_STATE[0]
extern unsigned char MOVIE_ID[];
#define MOVIE_ID MOVIE_ID[0]
extern unsigned char MOVIE_PLAY_STATE[];
#define MOVIE_PLAY_STATE MOVIE_PLAY_STATE[0]
extern short DRAW_FROZEN[];
#define DRAW_FROZEN DRAW_FROZEN[0]
extern short D_800A60EA_[];
#define D_800A60EA D_800A60EA_[0]
extern short PLAYER_X[];
#define PLAYER_X PLAYER_X[0]
extern short D_800A60D2_[];
#define D_800A60D2 D_800A60D2_[0]
extern short PLAYER_HEALTH[];
#define PLAYER_HEALTH PLAYER_HEALTH[0]
extern void AnimLoadDuration(TObj *);
extern void applyAnimVelocityX(TObj *, unsigned short);
extern int showMessageBox(int, int, int, int);
extern void setEventStarted(int, int, int);
extern void setEventComplete(int, int);
extern void stopBgm(int);
extern void ThreadCreate(int, void *);
extern void moviePlayerTask();
extern void startAreaBgm(void);
extern void dispatchAreaItemUpdate(TObj *, Pos *, int);
extern void probeSidesAndApplyTileResponse(TObj *, int, int);
extern void playerSetAnim(TObj *, short, short);
extern void addItemToInventory(int, int, int);
extern void playSFX(int);
extern int ObjCullRegister(TObj *);
extern void AnimAdvance(TObj *);
extern void freeObjectLayer2(TObj *);

/* Handler of a character that follows a script: messages, movements and start or end of events. */
void updateSceneSequence(TObj *o)
{
    short *e;
    Pos s;

    switch (o->b04) {
    case 0:
        if (GCD.bcefb >= 0x17) {
            if (GCD.bcddd != 0xff) o->wb4 = 4;
            else if (GCD.bd0c8 == 0) o->wb4 = 2;
            else if (GAME_PLAYER_HEALTH < GAME.playerMaxHealth) o->wb4 = 5;
            else o->wb4 = 3;
        } else if (GCD.bcddd == 0) o->wb4 = 0;
        else o->wb4 = 1;
        o->active = 2;
        o->wb6 = 0;
        o->w1e = 2;
        o->b0d = 0;
        {
            int d = (int)D_1F8002D4;
            void *a = D_80134DB4[0];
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
        e = D_80131370[(unsigned short)o->wb4];
        e += (unsigned short)o->wb6 * 2;
        switch (e[0]) {
        case 0:
            break;
        case 24:
            o->step = 0;
            o->b04 = 0;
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
                o->anim = D_80134DB8[0];
                AnimLoadDuration(o);
                o->animFrame = 1;
                o->step++;
            case 1:
                if (o->h->p.whole < 0xe0) o->animFrame = 0;
                if (o->h->p.whole >= 0x121) o->animFrame = 1;
                applyAnimVelocityX(o, o->animFrame);
                if (PLAYER_H->p.whole >= 0x6d) PLAYER_H->p.whole = 0x6c;
                if (GAME_PLAYER_MODE == 3) break;
                if (PLAYER_H->p.whole < 0x69) break;
                if (!(JOYPAD_STATE & BUTTON_MASK_A)) break;
                PLAYER_H->p.whole = 0x68;
                o->step = 0;
                o->wb6++;
                break;
            }
            break;
        case 3:
            switch (o->step) {
            case 0:
                o->anim = D_80134DB8[0];
                AnimLoadDuration(o);
                o->animFrame = 1;
                o->step++;
            case 1:
                if (o->h->p.whole < 0xc4) o->animFrame = 0;
                if (o->h->p.whole >= 0xf5) o->animFrame = 1;
                applyAnimVelocityX(o, o->animFrame);
                if (PLAYER_H->p.whole >= 0x95) PLAYER_H->p.whole = 0x94;
                if (GAME_PLAYER_MODE == 3) break;
                if (PLAYER_H->p.whole < 0x91) break;
                if (!(JOYPAD_STATE & BUTTON_MASK_A)) break;
                PLAYER_H->p.whole = 0x90;
                o->step = 0;
                o->wb6++;
                break;
            }
            break;
        case 4:
            switch (o->step) {
            case 0:
                o->anim = D_80134DB8[0];
                AnimLoadDuration(o);
                o->animFrame = 1;
                o->step++;
            case 1:
                if (o->h->p.whole < 0xc4) o->animFrame = 0;
                if (o->h->p.whole >= 0xf5) o->animFrame = 1;
                applyAnimVelocityX(o, o->animFrame);
                if (GAME_PLAYER_MODE == 3) break;
                if ((unsigned short)(PLAYER_H->p.whole - o->a.p.whole + 0x20) >= 0x40) break;
                if (!(JOYPAD_STATE & BUTTON_MASK_A)) break;
                o->step = 0;
                o->wb6++;
                break;
            }
            break;
        case 5:
            o->anim = D_80134DBC[0];
            if (o->a.p.whole > PLAYER_X) o->animFrame = 1;
            else o->animFrame = 0;
            AnimLoadDuration(o);
            o->d90 = showMessageBox(2, e[1], 0xdc, 0x9c);
            o->wb6++;
            break;
        case 6:
            o->anim = D_80134DB4[0];
            if (o->a.p.whole > PLAYER_X) o->animFrame = 1;
            else o->animFrame = 0;
            AnimLoadDuration(o);
            o->d90 = showMessageBox(2, e[1], 0xdc, 0x9c);
            o->wb6++;
            break;
        case 7:
            if (((unsigned char *)o->d90)[4] < 2) break;
            o->anim = D_80134DB4[0];
            AnimLoadDuration(o);
            ((unsigned char *)o->d90)[4]++;
            o->wb6++;
            break;
        case 8:
            setEventStarted(e[1], 0, 0);
            o->wb6++;
            break;
        case 9:
            setEventComplete(e[1], 0);
            o->wb6++;
            break;
        case 10:
            switch (o->step) {
            case 0:
                if (SCRIPT_FLAGS[e[1]] != 0xff) {
                    setEventComplete(e[1], 0);
                    o->timer = 300;
                    o->step++;
                    break;
                }
                o->wb6++;
                break;
            case 1:
                if (--o->timer == 0) {
                    o->step = 0;
                    o->wb6++;
                }
                break;
            }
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
            D_8009C93F = 1;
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
            if (PLAYER_H->p.whole > 104) PLAYER_H->p.whole = 104;
            o->wb6++;
            break;
        case 20:
            switch (o->step) {
            case 0:
                o->animFrame = 0;
                o->anim = D_80134DB8[0];
                AnimLoadDuration(o);
                o->movetab = MOVE_TABLE_0;
                o->step++;
            case 1:
                applyAnimVelocityX(o, 0);
                if (o->a.p.whole < 261) break;
                o->anim = D_80134DB4[0];
                D_8009C93B = 1;
                AnimLoadDuration(o);
                o->w22 = 60;
                o->wb8 = 0;
                o->step++;
                break;
            case 2:
                if (--o->w22 == 0) {
                    s.x = o->h->p.whole;
                    s.y = o->y.p.whole;
                    s.z = o->d->p.whole;
                    dispatchAreaItemUpdate(o, &s, 1);
                    o->step = 0;
                    o->animFrame = 1;
                    o->wb6++;
                }
                break;
            }
            break;
        case 21:
            switch (o->step) {
            case 0:
                o->animFrame = 1;
                o->anim = D_80134DB8[0];
                AnimLoadDuration(o);
                o->movetab = MOVE_TABLE_0;
                o->wb8 = 1;
                o->step++;
            case 1:
                applyAnimVelocityX(o, 1);
                if (o->a.p.whole >= 176) break;
                o->anim = D_80134DC0[0];
                AnimLoadDuration(o);
                o->w22 = 60;
                o->wb8 = 2;
                o->step++;
                break;
            case 2:
                if (--o->w22 == 0) {
                    o->step = 0;
                    o->animFrame = 1;
                    o->wb6++;
                }
                break;
            }
            break;
        case 22:
            addItemToInventory(0x24, 1, 1);
            o->wb6++;
            break;
        case 23:
            {
                int v = GAME.playerMaxHealth;
                PLAYER_HEALTH = v;
                D_800A60D2 = v;
                GAME_PLAYER_HEALTH = v;
            }
            playSFX(10);
            o->wb6++;
            break;
        case 25:
            o->wb6++;
            o->step = 0;
            o->wba = o->wb6;
            break;
        case 26:
            o->wb6 = o->wba;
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
