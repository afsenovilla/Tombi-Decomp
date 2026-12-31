// FUNC 80116fe0 2516 X013
// MATCHING 80116fe0 2516
// VERSION SCUS_94236 x13 80116330 2516
#include "spad.h"
#if defined(VERSION_SCUS_94236)
#define FPS 60 /* USA (NTSC): play time counted in 60 Hz frames */
#else
#define FPS 50
#endif
#include "gcd.h"
#include "gv2.h"
#include "gvars.h"
#include "gamestate.h"
#include "gametask.h"
typedef struct { short x, y; } XY;
typedef struct { short op, arg; } CMD;
typedef struct O {
    unsigned char active, visible, type, subtype, b04, step, state, substep;
    char p08[0x20 - 8];
    short timer;
    char p22[0x90 - 0x22];
    struct O *d90;
    char p94[0xb4 - 0x94];
    unsigned short wb4, wb6;
} O;
typedef struct {
    unsigned char active, visible, type, subtype, b04, step, state, substep;
    char p08[0x12 - 8];
    short xw;
    char p14[0x2e - 0x14];
    unsigned short animFrame;
} PL;
typedef struct { char p[0x4a]; short w4a, w4c, w4e; } Q;

extern PL PLAYER;
extern CMD *D_801181FC[];
extern XY D_80118200[];
extern unsigned char GAME_FADE_SCREEN_CONTROL[];
#define GAME_FADE_SCREEN_CONTROL GAME_FADE_SCREEN_CONTROL[0]
extern unsigned char SCRIPT_FLAGS[];
extern int GAME_STATS_PLAY_HOURS, GAME_STATS_PLAY_MINUTES, GAME_STATS_EVENTS_STARTED, GAME_STATS_EVENTS_CLEARED;
extern char moviePlayerTask[];
extern void playerSetAnim(PL *, int, int);
extern O *showMessageBox(int, int, int, int);
extern void setEventStarted(int, int, int);
extern void setEventComplete(int, int);
extern void stopBgm(int);
extern void ThreadCreate(int, char *);
extern void startAreaBgm(void);
extern void drawGameStats(int, int, int, int);
extern void freeObjectLayer2(O *);

/* Handler of a character that follows a script: messages, movements and start or end of events. */
void updateSceneSequence(O *o)
{
    CMD *c;
    PL *p;
    int i;
    unsigned int t, h;
    char pad[16];

    switch (o->b04) {
    case 0:
        o->wb4 = 0;
        o->wb6 = 0;
        o->active = 2;
        o->timer = 0;
        ((unsigned char*)&GCD.bd088)[0] = 0;
        o->step = 0;
        o->b04++;
        break;
    case 1:
        c = D_801181FC[o->wb4];
        c += o->wb6;
        p = &PLAYER;
        switch (c->op) {
        case 0:
            TASK_C->state1 = 2;
            TASK_C->mode = 0;
            TASK_C->step = 0;
            break;
        case 1:
            ((unsigned char*)&GCD.bd088)[0] = c->arg;
            o->wb6++;
            break;
        case 2:
            if (o->timer == 0) {
                o->timer = c->arg;
                break;
            }
            if (--o->timer != 0) break;
            o->step = 0;
            o->wb6++;
            break;
        case 3:
            switch (o->step) {
            case 0:
                if (*(unsigned short *)&p->b04 != 0x6505) break;
                GVARS.playerLanded = 1;
                GVARS.b3f = 1;
                o->timer = 1;
                o->step++;
                break;
            case 1:
                if (--o->timer != 0) break;
                PLAYER.b04 = 5;
                PLAYER.step = 0x64;
                PLAYER.state = 0;
                PLAYER.animFrame = 1;
                playerSetAnim(p, 0, 0);
                o->step = 0;
                o->wb6++;
                break;
            }
            break;
        case 4:
            o->d90 = showMessageBox(2, c->arg, D_80118200[((unsigned char*)&GCD.bd088)[0] & 0xf].x, D_80118200[((unsigned char*)&GCD.bd088)[0] & 0xf].y);
            o->wb6++;
            break;
        case 5:
            if (o->d90->b04 < 2) break;
            o->d90->b04++;
            o->wb6++;
            break;
        case 6:
            setEventStarted(c->arg, 0, 0);
            o->wb6++;
            break;
        case 7:
            setEventComplete(c->arg, 0);
            o->wb6++;
            break;
        case 8:
            break;
        case 9:
            GAME_FADE_SCREEN_CONTROL = 3;
            PLAYER.xw++;
            o->wb6++;
            break;
        case 10:
            PLAYER.xw++;
            if (GAME_FADE_SCREEN_CONTROL != 1) break;
            PLAYER.b04 = 5;
            PLAYER.step = 0x40;
            PLAYER.state = 0;
            PLAYER.visible = 0;
            o->wb6++;
            break;
        case 11:
            GAME_FADE_SCREEN_CONTROL = 4;
            o->wb6++;
            break;
        case 12:
            if (GAME_FADE_SCREEN_CONTROL != 0) break;
            o->wb6++;
            break;
        case 13:
            SPAD.b1cc = 1;
            SPAD.b1cd = 0x14;
            SPAD.s1c6 = 2;
            stopBgm(0);
            ThreadCreate(1, moviePlayerTask);
            o->wb6++;
            break;
        case 14:
            startAreaBgm();
            o->wb6++;
            break;
        case 15:
            switch (o->step) {
            case 0:
                PLAYER.animFrame = 0;
                playerSetAnim(p, 1, 0);
                o->step++;
                break;
            case 1:
                if (++PLAYER.xw < 0x105) break;
                PLAYER.animFrame = 1;
                playerSetAnim(p, 0, 0);
                o->step = 0;
                o->wb6++;
                break;
            }
            break;
        case 16:
            switch (o->step) {
            case 0:
                PLAYER.animFrame = 0;
                playerSetAnim(p, 1, 0);
                o->step++;
                break;
            case 1:
                if (++PLAYER.xw < 0x14b) break;
                o->step = 0;
                o->wb6++;
                break;
            }
            break;
        case 17:
            switch (o->step) {
            case 0:
                t = (*(unsigned int*)&GAME.totalTimePlayed);
                h = t / (FPS * 3600);
                GAME_STATS_EVENTS_STARTED = 0;
                GAME_STATS_PLAY_MINUTES = t / (FPS * 60) - h * 60;
                GAME_STATS_PLAY_HOURS = h % 1000;
                for (i = 0; i < 0x100; i++) {
                    if (i != 0x12 && SCRIPT_FLAGS[i]) GAME_STATS_EVENTS_STARTED++;
                }
                GAME_STATS_EVENTS_CLEARED = 0;
                for (i = 0; i < 0x100; i++) {
                    if (i != 0x12 && SCRIPT_FLAGS[i] == 0xff) GAME_STATS_EVENTS_CLEARED++;
                }
                o->step++;
            case 1:
                drawGameStats(GAME_STATS_PLAY_HOURS, GAME_STATS_PLAY_MINUTES, GAME_STATS_EVENTS_STARTED, GAME_STATS_EVENTS_CLEARED);
                if (!(SPAD.s1fc & 0x6008)) break;
                if (GCD.bce48 == 0xff && GCD.bcdcb == 0xff && GV2.sda != 0 && GCD.bce0b == 0xff) {
                    GAME_FADE_SCREEN_CONTROL = 3;
                    o->step = 0xb;
                    break;
                }
                o->timer = 1;
                o->step++;
                break;
            case 2:
                if (GCD.bce48 != 0xff) {
                    o->d90 = showMessageBox(3, 0, 0xa0, 0xa0);
                    o->timer = 0x168;
                    o->step++;
                } else {
                    o->step = 4;
                }
                break;
            case 3:
                if (--o->timer != 0 && o->d90->substep != 1) break;
                if (GCD.bcdcb == 0xff && GV2.sda != 0 && GCD.bce0b == 0xff) {
                    o->timer = 1;
                    o->step = 9;
                    break;
                }
                o->d90->b04 = 3;
                o->step++;
                break;
            case 4:
                if (GCD.bcdcb != 0xff) {
                    o->d90 = showMessageBox(3, 1, 0xa0, 0xa0);
                    o->timer = 0x168;
                    o->step++;
                } else {
                    o->step = 6;
                }
                break;
            case 5:
                if (--o->timer != 0 && o->d90->substep != 1) break;
                if (GV2.sda != 0 && GCD.bce0b == 0xff) {
                    o->timer = 1;
                    o->step = 9;
                    break;
                }
                o->d90->b04 = 3;
                o->step++;
                break;
            case 6:
                if (GV2.sda == 0) {
                    o->d90 = showMessageBox(3, 2, 0xa0, 0xa0);
                    o->timer = 0x168;
                    o->step++;
                } else {
                    o->step = 8;
                }
                break;
            case 7:
                if (--o->timer != 0 && o->d90->substep != 1) break;
                if (GCD.bce0b != 0xff) {
                    o->d90->b04 = 3;
                    o->step++;
                    break;
                }
                o->timer = 1;
                o->step = 9;
                break;
            case 8:
                if (GCD.bce0b != 0xff) {
                    o->d90 = showMessageBox(3, 3, 0xa0, 0xa0);
                    o->timer = 0x168;
                } else {
                    o->timer = 1;
                }
                o->step++;
                break;
            case 9:
                if (--o->timer != 0 && o->d90->substep != 1) break;
                o->d90->substep = 1;
                GAME_FADE_SCREEN_CONTROL = 3;
                o->step++;
                break;
            case 11:
                drawGameStats(GAME_STATS_PLAY_HOURS, GAME_STATS_PLAY_MINUTES, GAME_STATS_EVENTS_STARTED, GAME_STATS_EVENTS_CLEARED);
            case 10:
                if (GAME_FADE_SCREEN_CONTROL != 1) break;
                o->wb6++;
                break;
            }
            break;
        }
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
