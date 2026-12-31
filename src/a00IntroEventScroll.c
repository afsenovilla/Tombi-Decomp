// FUNC 80116818 1276 X000
// MATCHING 80116818 1276
// VERSION SLPS_01144 x00 80115AD0 1156
#if defined(VERSION_SLPS_01144)
#include "gcd.h"
#include "gv2.h"
#include "gvars.h"
#include "TOBJ.H"
#include "raw7.h"
#include "gamestate.h"
typedef struct { char pad[0x12]; short w12; char p14[2]; short w16; char p18[0x2e - 0x18]; short w2e; } G6038;
extern G6038 PLAYER;
extern unsigned char GAME_AREA00_INTRO_PHASE, D_8009C933;
extern short DRAW_FROZEN;
extern unsigned char MOVIE_PLAY_STATE, MOVIE_ID;
extern void updateCameraFollow(TObj *);
extern void updateCameraScroll(TObj *);
extern void setEventStarted(int, int, int);
extern void setEventComplete(int, int);
extern unsigned char *allocObjectUnlayered(void);
extern void keyOffActiveSfxVoices(void);
extern void FUN_8001f110(int);
extern void cdSeekStream(int);
extern void FUN_8001f4bc(void);
extern void startAreaBgm(void);
extern void FUN_8001d6a4();
extern void FUN_800171b8(int, void *);

/* Moves the object and advances the animation to the next step of its table. */
static __inline__ void slide(TObj *o)
{
    int v;
    int c;
    int *p;

    *(int *)o->d34 += o->y.raw;
    if (o->y.raw > 0) {
        p = (int *)o->d34;
        v = (short)o->animFrame;
        c = v < ((short *)p)[1];
    } else {
        p = (int *)o->d34;
        v = (short)o->animTimer;
        c = ((short *)p)[1] < v;
    }
    if (c) {
        *p = v << 16;
        o->y.raw = 0;
    }
}

/* Camera sequence of the event at the start of area 0. */
void func_80115AD0(TObj *o)
{
    G6038 *g = &PLAYER;
    unsigned char *p;

    switch (o->state) {
    case 0:
        updateCameraFollow(o);
        if (GAME.selectedSection != 0) break;
        if ((short)o->animFrame <= g->w12) g->w12 = o->animFrame;
        if (GVARS.hurtState != 0) break;
        if (g->w12 < 0x49e) break;
        if (g->w16 >= -0xe7) break;
        GAME_AREA00_INTRO_PHASE = 1;
        o->state++;
        setEventStarted(2, 0, 1);
        break;
    case 1:
        updateCameraFollow(o);
        if ((short)o->animFrame <= g->w12) g->w12 = o->animFrame;
        if (GVARS.hurtState != 0) break;
        if ((GAME.area00_eventControl & 1) && GVARS.b30 == 3) {
            g->w2e = 0;
            o->animFrame = 0x52e;
            o->y.raw = 0x10000;
            o->w48 = 0;
            GVARS.b3f = 1;
            GVARS.b42 = 1;
            keyOffActiveSfxVoices();
            FUN_8001f110(1);
            cdSeekStream(2);
            o->state++;
        } else if (g->w12 < 0x49e) {
            GAME_AREA00_INTRO_PHASE = 2;
            o->state--;
        }
        break;
    case 2:
        if (o->w48 != 0) {
            o->w48--;
            break;
        }
        slide(o);
        updateCameraScroll(o);
        if (o->y.raw != 0) break;
        if (o->visible == 0) {
            GVARS.b30 = 4;
            o->state = 4;
            o->animFrame = 0x5ae;
            o->y.raw = 0x20000;
            o->w48 = 0x78;
        } else {
            GVARS.b3e = 0;
            GVARS.b3f = 0;
            GVARS.b42 = 0;
            o->animTimer = 0xa0;
            o->animFrame = (*(unsigned short*)((char*)&o->h + 2));
            o->state++;
        }
        break;
    case 3:
        o->subtype = 0;
        o->state = 0;
        break;
    case 4:
        if (o->w48 != 0) {
            if (--o->w48 < 80) slide(o);
            if (o->w48 == 60) {
                ((unsigned char*)&GAME.fadeScreenControl)[0] = 3;
                ((unsigned char*)&GVARS.fadeEffect)[0] = 1;
            }
        } else {
            GAME_AREA00_INTRO_PHASE = 3;
            GVARS.b30 = 0;
            DRAW_FROZEN = 2;
            FUN_8001f4bc();
            o->state++;
            MOVIE_PLAY_STATE = 1;
            MOVIE_ID = 2;
            FUN_800171b8(1, FUN_8001d6a4);
        }
        break;
    case 5:
        if (MOVIE_PLAY_STATE == 0) {
            o->animFrame = 0x52e;
            DRAW_FROZEN = 0;
            *(int *)o->d34 = 0x52e0000;
            o->y.raw = 0;
            ((unsigned char*)&GAME.fadeScreenControl)[0] = 4;
            ((unsigned char*)&GVARS.fadeEffect)[0] = 0;
            o->state = 2;
            o->animTimer = 0x4c0;
            o->y.raw = -0x10000;
            o->visible = 1;
            startAreaBgm();
            setEventComplete(2, 0);
        }
        break;
    }
}
#else
#include "gcd.h"
#include "gv2.h"
#include "gvars.h"
#include "TOBJ.H"
#include "raw7.h"
#include "gamestate.h"
typedef struct { char pad[0x12]; short w12; char p14[2]; short w16; char p18[0x2e - 0x18]; short w2e; } G6038;
extern G6038 PLAYER;
extern unsigned char GAME_AREA00_INTRO_PHASE, D_8009C933;
extern short DRAW_FROZEN;
extern unsigned char MOVIE_PLAY_STATE, MOVIE_ID;
extern void updateCameraFollow(TObj *);
extern void updateCameraScroll(TObj *);
extern void setEventStarted(int, int, int);
extern void setEventComplete(int, int);
extern unsigned char *allocObjectUnlayered(void);
extern void keyOffActiveSfxVoices(void);
extern void FUN_8001f110(int);
extern void cdSeekStream(int);
extern void FUN_8001f4bc(void);
extern void startAreaBgm(void);
extern void FUN_8001d6a4();
extern void FUN_800171b8(int, void *);

/* Moves the object and advances the animation to the next step of its table. */
static __inline__ void slide(TObj *o)
{
    int v;
    int c;
    int *p;

    *(int *)o->d34 += o->y.raw;
    if (o->y.raw > 0) {
        p = (int *)o->d34;
        v = (short)o->animFrame;
        c = v < ((short *)p)[1];
    } else {
        p = (int *)o->d34;
        v = (short)o->animTimer;
        c = ((short *)p)[1] < v;
    }
    if (c) {
        *p = v << 16;
        o->y.raw = 0;
    }
}

/* Camera sequence of the event at the start of area 0. */
void a00IntroEventScroll(TObj *o)
{
    G6038 *g = &PLAYER;
    unsigned char *p;

    switch (o->state) {
    case 0:
        updateCameraFollow(o);
        if (GAME.selectedSection != 0) break;
        if ((short)o->animFrame <= g->w12) g->w12 = o->animFrame;
        if (GVARS.hurtState != 0) break;
        if (g->w12 < 0x49e) break;
        if (g->w16 >= -0xe7) break;
        GAME_AREA00_INTRO_PHASE = 1;
        o->state++;
        setEventStarted(2, 0, 1);
        if (GCD.bd095 != 0) break;
        p = allocObjectUnlayered();
        if (p == 0) break;
        p[0] = 1;
        p[2] = 0xd;
        p[3] = 1;
        if (D_8009C933 == 0) {
            GVARS.b3f = 1;
            GVARS.b42 = 1;
            GV2.bb0 = 0;
            p[1] = 0;
        } else {
            p[1] = 1;
        }
        GCD.bd095 = 1;
        break;
    case 1:
        updateCameraFollow(o);
        if ((short)o->animFrame <= g->w12) g->w12 = o->animFrame;
        if (GVARS.hurtState != 0) break;
        if ((GAME.area00_eventControl & 1) && GVARS.b30 == 3) {
            g->w2e = 0;
            o->animFrame = 0x52e;
            o->y.raw = 0x10000;
            o->w48 = 0;
            GVARS.b3f = 1;
            GVARS.b42 = 1;
            keyOffActiveSfxVoices();
            FUN_8001f110(1);
            cdSeekStream(2);
            o->state++;
        } else if (g->w12 < 0x49e) {
            GAME_AREA00_INTRO_PHASE = 2;
            o->state--;
        }
        break;
    case 2:
        if (o->w48 != 0) {
            o->w48--;
            break;
        }
        slide(o);
        updateCameraScroll(o);
        if (o->y.raw != 0) break;
        if (o->visible == 0) {
            GVARS.b30 = 4;
            o->state = 4;
            o->animFrame = 0x5ae;
            o->y.raw = 0x20000;
            o->w48 = 0x78;
        } else {
            GVARS.b3e = 0;
            GVARS.b3f = 0;
            GVARS.b42 = 0;
            o->animTimer = 0xa0;
            o->animFrame = (*(unsigned short*)((char*)&o->h + 2));
            o->state++;
        }
        break;
    case 3:
        o->subtype = 0;
        o->state = 0;
        break;
    case 4:
        if (o->w48 != 0) {
            if (--o->w48 < 80) slide(o);
            if (o->w48 == 60) {
                ((unsigned char*)&GAME.fadeScreenControl)[0] = 3;
                ((unsigned char*)&GVARS.fadeEffect)[0] = 1;
            }
        } else {
            GAME_AREA00_INTRO_PHASE = 3;
            GVARS.b30 = 0;
            DRAW_FROZEN = 2;
            FUN_8001f4bc();
            o->state++;
            MOVIE_PLAY_STATE = 1;
            MOVIE_ID = 2;
            FUN_800171b8(1, FUN_8001d6a4);
        }
        break;
    case 5:
        if (MOVIE_PLAY_STATE == 0) {
            o->animFrame = 0x52e;
            DRAW_FROZEN = 0;
            *(int *)o->d34 = 0x52e0000;
            o->y.raw = 0;
            ((unsigned char*)&GAME.fadeScreenControl)[0] = 4;
            ((unsigned char*)&GVARS.fadeEffect)[0] = 0;
            o->state = 2;
            o->animTimer = 0x4c0;
            o->y.raw = -0x10000;
            o->visible = 1;
            startAreaBgm();
            setEventComplete(2, 0);
        }
        break;
    }
}
#endif
