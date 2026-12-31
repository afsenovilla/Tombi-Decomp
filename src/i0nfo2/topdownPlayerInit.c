// FUNC 800e99b0 716 I0NFO2
// MATCHING 800e99b0 716
// VERSION SLPS_01144 info2 800EB430 692
// VERSION SCES_01331_R0 i0nfo2 800E94B0 672
#if defined(VERSION_SCES_01331_R0)
// PAL Rev 0 version of PAL i0nfo2 800E99B0 (topdownPlayerInit.c): the Rev 1 C without the GetGraphType() checks (Rev 1 added them for the
// 24-bit display modes; GetGraphType() is 0 here)
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"
#include "raw7.h"
#include "spad.h"
#include "gamestate.h"
extern void AnimLoadDuration(TObj *o);
extern void topdownSpawnPlayerShadow(TObj *o);
extern int GetGraphType(void);
extern void *MAP_PLAYER_IDLE_ANIM_D2;
extern char D_80011790[];
extern unsigned short D_8007A024[][2];
typedef struct { unsigned char b0; char p1[0x13]; unsigned short w14; char p16[0x12]; unsigned short w28, w2a, w2c, w2e; } P330;
extern P330 *PLAYER_EXT;
extern unsigned char D_8009C990[];
extern unsigned char D_8009CEF7[];
extern unsigned char D_8009CF06[];
extern unsigned char D_8009D006[];
extern signed char GAME_PLAYER_MODE[];
extern unsigned char GAME_EQUIPPED_PANTS[];
extern unsigned short D_800A6040[];
extern unsigned char D_800A60A3[];
extern unsigned char D_800A60FA[];
extern unsigned short D_800A60FC[];
extern unsigned char D_800EECE8[];
extern unsigned short GAME_SELECTED_SPAWN_POINT;
extern unsigned char GAME_PLAYER_HEALTH;

/* Sets up the player on entering a room seen from above, with their shadow. */
void func_800EB430(TObj *o)
{
    short pad[4];
    PLAYER_EXT = (P330 *)((char *)o + 0xe8);
    if (o->step == 0) {
        o->anim = D_80011790;
        AnimLoadDuration(o);
        PLAYER_EXT->w14 = (0 == 1 || 0 == 2) ? 0 : 0;
        o->w1e = 0;
        D_800A60FA[0] = GAME_EQUIPPED_PANTS[0];
        D_800A6040[0] = D_8007A024[D_8009C990[0]][0];
        D_800A60FC[0] = D_8007A024[GAME_EQUIPPED_PANTS[0]][1];
        PLAYER_EXT->w28 = 0xFFFF;
        PLAYER_EXT->w2a = 0xFFFF;
        PLAYER_EXT->w2e = 0xFFFF;
        PLAYER_EXT->b0 = 0;
        o->visible = 1;
        o->b0a = 1;
        o->ba5 = 0;
        o->wb0 = 0;
        o->velH = 0;
        o->velV = 0;
        o->wb2 = 0;
        o->b6b = 1;
        o->b9d = 0;
        if (D_8009CF06[0] != 0) o->subtype = 1;
        if (GAME.selectedSpawnPoint != 0) o->animFrame = 4;
        o->w9a = GAME_PLAYER_HEALTH;
        o->w98 = GAME.playerHealth;
        *(signed char *)&o->b0f = -8;
        o->d3c = SPAD.i2f0;
        o->anim = MAP_PLAYER_IDLE_ANIM_D2;
        AnimLoadDuration(o);
        topdownSpawnPlayerShadow(o);
        D_800A60A3[0] = 0;
        switch (GAME.selectedArea) {
        case 5:
            switch (GAME_SELECTED_SPAWN_POINT) {
            case 0: o->animFrame = 6;
            case 1: o->animFrame = 6;
            case 2: o->animFrame = 6;
            }
            break;
        case 8:
            switch (GAME_SELECTED_SPAWN_POINT) {
            case 0: o->animFrame = 2;
            case 1: o->animFrame = 6;
            }
            break;
        case 0x13:
            switch (GAME_SELECTED_SPAWN_POINT) {
            case 0: o->animFrame = 6;
            case 1: o->animFrame = 6;
            }
            break;
        }
        o->b04 = 1;
        o->step = 0x63;
        o->state = 0;
        o->animFrame = 6;
        if (GAME_PLAYER_MODE[0] == 3) {
            o->b04 = 4;
            o->step = 5;
            o->state = 0;
            o->substep = 0;
        }
    }
}
#else
#include "TOBJ.H"
#include "raw7.h"
#include "spad.h"
#include "gamestate.h"
extern void AnimLoadDuration(TObj *o);
extern void topdownSpawnPlayerShadow(TObj *o);
extern int GetGraphType(void);
extern void *MAP_PLAYER_IDLE_ANIM_D2;
extern char D_80011790[];
extern unsigned short D_8007A024[][2];
typedef struct { unsigned char b0; char p1[0x13]; unsigned short w14; char p16[0x12]; unsigned short w28, w2a, w2c, w2e; } P330;
extern P330 *PLAYER_EXT;
extern unsigned char D_8009C990[];
extern unsigned char D_8009CEF7[];
extern unsigned char D_8009CF06[];
extern unsigned char D_8009D006[];
extern signed char GAME_PLAYER_MODE[];
extern unsigned char GAME_EQUIPPED_PANTS[];
extern unsigned short D_800A6040[];
extern unsigned char D_800A60A3[];
extern unsigned char D_800A60FA[];
extern unsigned short D_800A60FC[];
extern unsigned char D_800EECE8[];
extern unsigned short GAME_SELECTED_SPAWN_POINT;
extern unsigned char GAME_PLAYER_HEALTH;

/* Sets up the player on entering a room seen from above, with their shadow. */
void topdownPlayerInit(TObj *o)
{
    short pad[4];
    PLAYER_EXT = (P330 *)((char *)o + 0xF8);
    if (o->step == 0) {
        o->anim = D_80011790;
        AnimLoadDuration(o);
        PLAYER_EXT->w14 = (0 == 1 || 0 == 2) ? 0 : 0;
        o->w1e = 0;
        D_800A60FA[0] = GAME_EQUIPPED_PANTS[0];
        D_800A6040[0] = D_8007A024[D_8009C990[0]][0];
        D_800A60FC[0] = D_8007A024[GAME_EQUIPPED_PANTS[0]][1];
        PLAYER_EXT->w28 = 0xFFFF;
        PLAYER_EXT->w2a = 0xFFFF;
        PLAYER_EXT->w2e = 0xFFFF;
        PLAYER_EXT->b0 = 0;
        o->visible = 1;
        o->b0a = 1;
        o->ba5 = 0;
        o->wb0 = 0;
        o->velH = 0;
        o->velV = 0;
        o->wb2 = 0;
        o->b6b = 1;
        o->b9d = 0;
        if (D_8009CF06[0] != 0) o->subtype = 1;
        if (D_8009D006[0] != 0) o->subtype = 2;
        if (GAME.selectedSpawnPoint != 0) o->animFrame = 4;
        o->w9a = GAME_PLAYER_HEALTH;
        o->w98 = GAME.playerHealth;
        *(signed char *)&o->b0f = -8;
        o->d3c = SPAD.i2f0;
        o->anim = MAP_PLAYER_IDLE_ANIM_D2;
        AnimLoadDuration(o);
        topdownSpawnPlayerShadow(o);
        D_800A60A3[0] = 0;
        switch (GAME.selectedArea) {
        case 5:
            switch (GAME_SELECTED_SPAWN_POINT) {
            case 0: o->animFrame = 6;
            case 1: o->animFrame = 6;
            case 2: o->animFrame = 6;
            }
            break;
        case 8:
            switch (GAME_SELECTED_SPAWN_POINT) {
            case 0: o->animFrame = 2;
            case 1: o->animFrame = 6;
            }
            break;
        case 0x13:
            switch (GAME_SELECTED_SPAWN_POINT) {
            case 0: o->animFrame = 6;
            case 1: o->animFrame = 6;
            }
            break;
        }
        o->b04 = 1;
        o->step = 0x63;
        o->state = 0;
        o->animFrame = 6;
        if (GAME_PLAYER_MODE[0] == 3) {
            o->b04 = 4;
            o->step = 5;
            o->state = 0;
            o->substep = 0;
        }
    }
}
#endif
#else
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"
#include "raw7.h"
#include "spad.h"
#include "gamestate.h"
extern void AnimLoadDuration(TObj *o);
extern void topdownSpawnPlayerShadow(TObj *o);
extern int GetGraphType(void);
extern void *MAP_PLAYER_IDLE_ANIM_D2;
extern char D_80011790[];
extern unsigned short D_8007A024[][2];
typedef struct { unsigned char b0; char p1[0x13]; unsigned short w14; char p16[0x12]; unsigned short w28, w2a, w2c, w2e; } P330;
extern P330 *PLAYER_EXT;
extern unsigned char D_8009C990[];
extern unsigned char D_8009CEF7[];
extern unsigned char D_8009CF06[];
extern unsigned char D_8009D006[];
extern signed char GAME_PLAYER_MODE[];
extern unsigned char GAME_EQUIPPED_PANTS[];
extern unsigned short D_800A6040[];
extern unsigned char D_800A60A3[];
extern unsigned char D_800A60FA[];
extern unsigned short D_800A60FC[];
extern unsigned char D_800EECE8[];
extern unsigned short GAME_SELECTED_SPAWN_POINT;
extern unsigned char GAME_PLAYER_HEALTH;

/* Sets up the player on entering a room seen from above, with their shadow. */
void func_800EB430(TObj *o)
{
    short pad[4];
    PLAYER_EXT = (P330 *)((char *)o + 0xe8);
    if (o->step == 0) {
        o->anim = D_80011790;
        AnimLoadDuration(o);
        PLAYER_EXT->w14 = (GetGraphType() == 1 || GetGraphType() == 2) ? 0 : 0;
        o->w1e = 0;
        D_800A60FA[0] = GAME_EQUIPPED_PANTS[0];
        D_800A6040[0] = D_8007A024[D_8009C990[0]][0];
        D_800A60FC[0] = D_8007A024[GAME_EQUIPPED_PANTS[0]][1];
        PLAYER_EXT->w28 = 0xFFFF;
        PLAYER_EXT->w2a = 0xFFFF;
        PLAYER_EXT->w2e = 0xFFFF;
        PLAYER_EXT->b0 = 0;
        o->visible = 1;
        o->b0a = 1;
        o->ba5 = 0;
        o->wb0 = 0;
        o->velH = 0;
        o->velV = 0;
        o->wb2 = 0;
        o->b6b = 1;
        o->b9d = 0;
        if (D_8009CF06[0] != 0) o->subtype = 1;
        if (GAME.selectedSpawnPoint != 0) o->animFrame = 4;
        o->w9a = GAME_PLAYER_HEALTH;
        o->w98 = GAME.playerHealth;
        *(signed char *)&o->b0f = -8;
        o->d3c = SPAD.i2f0;
        o->anim = MAP_PLAYER_IDLE_ANIM_D2;
        AnimLoadDuration(o);
        topdownSpawnPlayerShadow(o);
        D_800A60A3[0] = 0;
        switch (GAME.selectedArea) {
        case 5:
            switch (GAME_SELECTED_SPAWN_POINT) {
            case 0: o->animFrame = 6;
            case 1: o->animFrame = 6;
            case 2: o->animFrame = 6;
            }
            break;
        case 8:
            switch (GAME_SELECTED_SPAWN_POINT) {
            case 0: o->animFrame = 2;
            case 1: o->animFrame = 6;
            }
            break;
        case 0x13:
            switch (GAME_SELECTED_SPAWN_POINT) {
            case 0: o->animFrame = 6;
            case 1: o->animFrame = 6;
            }
            break;
        }
        o->b04 = 1;
        o->step = 0x63;
        o->state = 0;
        o->animFrame = 6;
        if (GAME_PLAYER_MODE[0] == 3) {
            o->b04 = 4;
            o->step = 5;
            o->state = 0;
            o->substep = 0;
        }
    }
}
#else
#include "TOBJ.H"
#include "raw7.h"
#include "spad.h"
#include "gamestate.h"
extern void AnimLoadDuration(TObj *o);
extern void topdownSpawnPlayerShadow(TObj *o);
extern int GetGraphType(void);
extern void *MAP_PLAYER_IDLE_ANIM_D2;
extern char D_80011790[];
extern unsigned short D_8007A024[][2];
typedef struct { unsigned char b0; char p1[0x13]; unsigned short w14; char p16[0x12]; unsigned short w28, w2a, w2c, w2e; } P330;
extern P330 *PLAYER_EXT;
extern unsigned char D_8009C990[];
extern unsigned char D_8009CEF7[];
extern unsigned char D_8009CF06[];
extern unsigned char D_8009D006[];
extern signed char GAME_PLAYER_MODE[];
extern unsigned char GAME_EQUIPPED_PANTS[];
extern unsigned short D_800A6040[];
extern unsigned char D_800A60A3[];
extern unsigned char D_800A60FA[];
extern unsigned short D_800A60FC[];
extern unsigned char D_800EECE8[];
extern unsigned short GAME_SELECTED_SPAWN_POINT;
extern unsigned char GAME_PLAYER_HEALTH;

/* Sets up the player on entering a room seen from above, with their shadow. */
void topdownPlayerInit(TObj *o)
{
    short pad[4];
    PLAYER_EXT = (P330 *)((char *)o + 0xF8);
    if (o->step == 0) {
        o->anim = D_80011790;
        AnimLoadDuration(o);
        PLAYER_EXT->w14 = (GetGraphType() == 1 || GetGraphType() == 2) ? 0 : 0;
        o->w1e = 0;
        D_800A60FA[0] = GAME_EQUIPPED_PANTS[0];
        D_800A6040[0] = D_8007A024[D_8009C990[0]][0];
        D_800A60FC[0] = D_8007A024[GAME_EQUIPPED_PANTS[0]][1];
        PLAYER_EXT->w28 = 0xFFFF;
        PLAYER_EXT->w2a = 0xFFFF;
        PLAYER_EXT->w2e = 0xFFFF;
        PLAYER_EXT->b0 = 0;
        o->visible = 1;
        o->b0a = 1;
        o->ba5 = 0;
        o->wb0 = 0;
        o->velH = 0;
        o->velV = 0;
        o->wb2 = 0;
        o->b6b = 1;
        o->b9d = 0;
        if (D_8009CF06[0] != 0) o->subtype = 1;
        if (D_8009D006[0] != 0) o->subtype = 2;
        if (GAME.selectedSpawnPoint != 0) o->animFrame = 4;
        o->w9a = GAME_PLAYER_HEALTH;
        o->w98 = GAME.playerHealth;
        *(signed char *)&o->b0f = -8;
        o->d3c = SPAD.i2f0;
        o->anim = MAP_PLAYER_IDLE_ANIM_D2;
        AnimLoadDuration(o);
        topdownSpawnPlayerShadow(o);
        D_800A60A3[0] = 0;
        switch (GAME.selectedArea) {
        case 5:
            switch (GAME_SELECTED_SPAWN_POINT) {
            case 0: o->animFrame = 6;
            case 1: o->animFrame = 6;
            case 2: o->animFrame = 6;
            }
            break;
        case 8:
            switch (GAME_SELECTED_SPAWN_POINT) {
            case 0: o->animFrame = 2;
            case 1: o->animFrame = 6;
            }
            break;
        case 0x13:
            switch (GAME_SELECTED_SPAWN_POINT) {
            case 0: o->animFrame = 6;
            case 1: o->animFrame = 6;
            }
            break;
        }
        o->b04 = 1;
        o->step = 0x63;
        o->state = 0;
        o->animFrame = 6;
        if (GAME_PLAYER_MODE[0] == 3) {
            o->b04 = 4;
            o->step = 5;
            o->state = 0;
            o->substep = 0;
        }
    }
}
#endif
#endif
