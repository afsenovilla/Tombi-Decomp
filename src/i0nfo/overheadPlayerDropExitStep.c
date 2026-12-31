// FUNC 800e947c 432 I0NFO
// MATCHING 800e947c 432
// VERSION SLPS_01144 info 800EAC60 416
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"
#include "raw7.h"
extern void func_8001E4F0(int a);
extern void func_8001F110(int a);
extern void func_8001FEC0(TObj *o);
extern void overheadPlayerSetMoveAnim(TObj *o);
extern TObj *PLAYER_EXT;
extern signed char GAME_FADE_SCREEN_CONTROL[];
extern signed char GAME_PLAYER_MODE;

/* The player leaves the room: moves out of the screen, fade out and change of place. */
void func_800EAC60(TObj *o)
{
    TObj *p;
    short s;
    switch (o->state) {
    case 0:
        o->active = 4;
        PLAYER_EXT->timer = 0;
        o->timer = 0x1E;
        o->d8c = 0;
        S16(o, 0xd0) = 0;
        o->w22 = 0;
        o->d8c = 0;
        o->velX = 0;
        o->velY = 0;
        GAME_PLAYER_MODE = 3;
        o->d8c = 0;
        func_8001F110(1);
        o->state++;
        break;
    case 1:
        if (o->substep != 0 && !(*(unsigned short *)0x1F8001F8 & 3)) func_8001E4F0(0x16);
        func_8001FEC0(o);
        o->y.raw += o->velY << 8;
        o->velY -= 0x30;
        s = --o->timer;
        if (s <= 0) {
            o->timer = 0x3C;
            GAME_FADE_SCREEN_CONTROL[0] = 3;
            o->state++;
        }
        break;
    case 2:
        func_8001FEC0(o);
        o->y.raw += o->velY << 8;
        o->velY -= 0x30;
        if (o->timer != 0) {
            if (--o->timer <= 0) {
                p = *(TObj **)0x1F8001D4;
                p->w4c = 7;
                p->w4e = 0;
            }
        }
        break;
    }
}
#else
#include "TOBJ.H"
#include "raw7.h"
extern void func_8001E4F0(int a);
extern void func_8001F110(int a);
extern void func_8001FEC0(TObj *o);
extern void overheadPlayerSetMoveAnim(TObj *o);
extern TObj *PLAYER_EXT;
extern signed char GAME_FADE_SCREEN_CONTROL[];
extern signed char GAME_PLAYER_MODE;

/* The player leaves the room: moves out of the screen, fade out and change of place. */
void overheadPlayerDropExitStep(TObj *o)
{
    TObj *p;
    short s;
    switch (o->state) {
    case 0:
        o->active = 4;
        PLAYER_EXT->timer = 0;
        PLAYER_EXT->animFrame = 0xFF;
        overheadPlayerSetMoveAnim(o);
        o->timer = 0x1E;
        o->d8c = 0;
        S16(o, 0xE0) = 0;
        o->w22 = 0;
        o->d8c = 0;
        o->velX = 0;
        o->velY = 0;
        GAME_PLAYER_MODE = 3;
        o->d8c = 0;
        func_8001F110(1);
        o->state++;
        break;
    case 1:
        if (o->substep != 0 && !(*(unsigned short *)0x1F8001F8 & 3)) func_8001E4F0(0x16);
        func_8001FEC0(o);
        o->y.raw += o->velY << 8;
        o->velY -= 0x30;
        s = --o->timer;
        if (s <= 0) {
            o->timer = 0x3C;
            GAME_FADE_SCREEN_CONTROL[0] = 3;
            o->state++;
        }
        break;
    case 2:
        func_8001FEC0(o);
        o->y.raw += o->velY << 8;
        o->velY -= 0x30;
        if (o->timer != 0) {
            if (--o->timer <= 0) {
                p = *(TObj **)0x1F8001D4;
                p->w4c = 7;
                p->w4e = 0;
            }
        }
        break;
    }
}
#endif
