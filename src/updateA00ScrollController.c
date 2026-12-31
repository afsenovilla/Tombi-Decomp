// FUNC 80116d14 2192 X000
// MATCHING 80116d14 2192
// VERSION SLPS_01144 x00 80115F54 2120
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"
typedef void (*Fn)(TObj *);
typedef struct { short s0, s2; } S2;
extern unsigned char GAME_DISABLE_SELECT_MENU[];
extern unsigned char GAME_AREA00_INTRO_PHASE, DAT_8009cda6, GVARS_PLAYER_LANDED, DAT_8009cdc0, DAT_8009ce0b, DAT_800a60da;
extern unsigned char DAT_8009cfed, GVARS_PLAYER_HURT_STATE, DAT_8009cda8, DAT_8009c93f, GAME_FADE_SCREEN_CONTROL, GVARS_FADE_EFFECT;
extern unsigned char DAT_8009d13f, DAT_8009c93e, DAT_8009c942;
extern signed char GAME_PLAYER_MODE;
extern unsigned short GAME_SELECTED_SECTION;
extern unsigned short GAME_SELECTED_SPAWN_POINT[];
extern unsigned char A00_SCROLL_CONTROLLER_MODE_BY_SECTION[];
extern Fn A00_SCROLL_CONTROLLER_HANDLERS[];
extern short PLAYER_H_WHOLE, PLAYER_Y_WHOLE, PLAYER_D_WHOLE;
extern short DRAW_FROZEN;
extern unsigned char MOVIE_PLAY_STATE, MOVIE_ID;
extern S2 *PLAYER_H;
extern char DAT_8001d6a4[];
extern unsigned int stepScrollReturnY(TObj *);
extern unsigned int stepScrollClearX(TObj *);
extern void cameraFollowPlayerX(TObj *);
extern void syncObjectTargetY(TObj *);
extern void updateCameraScroll(TObj *);
extern void setEventComplete(int, int);
extern void stepPlayerXToward(int);
extern int tryStartItemInteraction(TObj *, int, int);
extern void markSectionVisited(void);
extern void updateCameraFollow(TObj *);
extern void cameraEventScrollHandler(TObj *);
extern void FUN_8001f110(int);
extern void FUN_8001f4bc(void);
extern void FUN_800171b8(int, char *);
extern void startAreaBgm(void);

/* Camera of area 0 during the change between its scrolling sections. */
void func_80115F54(TObj *o)
{
    unsigned short f, t;

    switch (o->step) {
    case 0:
        f = o->animFrame;
        o->animFrame = 0x4b0;
        t = o->animTimer;
        o->visible = 0;
        ((unsigned char *)o)[0x70] = 0;
        ((unsigned char *)o)[0x71] = 0;
        ((unsigned char *)o)[0x72] = 0;
        ((unsigned char *)o)[0x73] = 0;
        ((unsigned short *)&o->h)[1] = f;
        ((unsigned short *)&o->h)[0] = t;
        o->step++;
    case 1:
        if (GAME_DISABLE_SELECT_MENU[0] != 0) {
            if (stepScrollReturnY(o) & stepScrollClearX(o)) GAME_DISABLE_SELECT_MENU[0] = 0;
            break;
        }
        o->subtype = 1;
        o->step++;
        if (GAME_AREA00_INTRO_PHASE == 3 || DAT_8009cda6 == 0xff) {
            o->subtype = 0;
            o->animFrame = ((unsigned short *)&o->h)[1];
            break;
        }
        if (GAME_AREA00_INTRO_PHASE == 1) GAME_AREA00_INTRO_PHASE = 2;
        break;
    case 2:
        if (GVARS_PLAYER_LANDED != 0) o->step++;
        cameraFollowPlayerX(o);
        *(unsigned char *)&o->d3c = 0;
        syncObjectTargetY(o);
        updateCameraScroll(o);
        break;
    case 3:
        {
            unsigned char v = A00_SCROLL_CONTROLLER_MODE_BY_SECTION[GAME_SELECTED_SECTION];
            o->state = 0;
            o->step = v;
        }
        break;
    case 4:
        A00_SCROLL_CONTROLLER_HANDLERS[o->subtype](o);
        switch (GAME_SELECTED_SPAWN_POINT[0]) {
        case 0:
        case 1:
            if (DAT_8009ce0b != 0 && DAT_800a60da == 2 && (unsigned)(*(unsigned short *)&PLAYER_H_WHOLE - 0x3f4) < 0x30) {
                stepPlayerXToward(0x40c);
                if (PLAYER_D_WHOLE >= 0x2e) {
                    if (!tryStartItemInteraction(o, 2, 2)) break;
                    o->step = 8;
                    break;
                }
            }
            if (PLAYER_H_WHOLE >= 0x4a2 && PLAYER_Y_WHOLE >= -0x3c) {
                if (!tryStartItemInteraction(o, 2, 0)) break;
                goto s8;
            }
            if (o->subtype == 1) break;
            if (PLAYER_H_WHOLE < 0x4ed) break;
            if (PLAYER_Y_WHOLE >= -0x95) break;
            GAME_SELECTED_SECTION = 1;
            markSectionVisited();
            o->state = 0;
            o->step++;
            break;
        case 2:
            if (DAT_8009cdc0 == 1) setEventComplete(0x1c, 0);
            GAME_SELECTED_SPAWN_POINT[0] = 0;
            break;
        default:
            GAME_SELECTED_SPAWN_POINT[0] = 0;
            break;
        }
        break;
    case 5:
        GAME_SELECTED_SPAWN_POINT[0] = 0;
        A00_SCROLL_CONTROLLER_HANDLERS[o->subtype](o);
        if (PLAYER_H_WHOLE < 0x4ec) {
            o->state = 0;
            o->step--;
            GAME_SELECTED_SECTION = 0;
            markSectionVisited();
            break;
        }
        if (PLAYER_H_WHOLE >= 0xa46 && PLAYER_Y_WHOLE >= -0x122) {
            if (tryStartItemInteraction(o, 2, 0)) o->step = 8;
            break;
        }
        if (PLAYER_H_WHOLE >= 0x9dd && PLAYER_Y_WHOLE < -0x18f) {
            GAME_SELECTED_SECTION = 2;
            o->step++;
            break;
        }
        if (DAT_8009cfed != 1) break;
        if (PLAYER_H_WHOLE < 0x938) break;
        if (PLAYER_Y_WHOLE < -0x64) break;
        if (tryStartItemInteraction(o, 2, 1)) o->step = 8;
        break;
    case 6:
        updateCameraFollow(o);
        if (PLAYER_Y_WHOLE < -0x2ed) {
            GAME_SELECTED_SPAWN_POINT[0] = 2;
            o->step++;
            break;
        }
        if (PLAYER_H_WHOLE >= 0x9dc) break;
        GAME_SELECTED_SECTION = 1;
        markSectionVisited();
        o->step--;
        break;
    case 7:
        updateCameraFollow(o);
        if (PLAYER_Y_WHOLE < -0x559 && PLAYER_D_WHOLE == 0x1c2 && PLAYER_H_WHOLE < 0x88c) {
            if (!tryStartItemInteraction(o, 2, 1)) break;
            o->step = 8;
            o->state = 0;
            break;
        }
        if (PLAYER_Y_WHOLE < -0x2ed) break;
        GAME_SELECTED_SPAWN_POINT[0] = 0;
        o->step--;
        break;
    case 8:
        cameraEventScrollHandler(o);
        break;
    case 9:
        A00_SCROLL_CONTROLLER_HANDLERS[o->subtype](o);
        if (GVARS_PLAYER_HURT_STATE != 0) break;
        {
        short k = PLAYER_H_WHOLE;
        unsigned short u = k;
        if (k < 0x78) {
            if (tryStartItemInteraction(o, 2, 0)) o->step = 8;
            break;
        }
        if ((unsigned short)(u - 0xf0) < 0x3c) {
            if (PLAYER_Y_WHOLE < -0x40) break;
            if (DAT_8009cda8 != 0) break;
            DAT_8009c93f = 1;
            FUN_8001f110(1);
            GAME_FADE_SCREEN_CONTROL = 3;
            GVARS_FADE_EFFECT = 0;
            o->step = 0xb;
            break;
        }
        if (k < 400) break;
        if (tryStartItemInteraction(o, 2, 1)) o->step = 8;
        }
        break;
    case 10:
        A00_SCROLL_CONTROLLER_HANDLERS[o->subtype](o);
        if (PLAYER_H_WHOLE < 0x29 && PLAYER_Y_WHOLE >= -0x126) {
            if (!tryStartItemInteraction(o, 2, 0)) break;
        s8:
            o->step = 8;
            o->state = 0;
            break;
        }
        if (DAT_8009d13f != 0) {
            if (PLAYER_H_WHOLE < 0x374) break;
            if (PLAYER_Y_WHOLE < -0x167) break;
            if (tryStartItemInteraction(o, 2, 1)) o->step = 8;
            break;
        }
        if (PLAYER_H_WHOLE < 0x373) break;
        PLAYER_H->s2 = 0x373;
        break;
    case 11:
        if (GAME_FADE_SCREEN_CONTROL != 1) break;
        DAT_8009cda8 = 0xff;
        DRAW_FROZEN = 2;
        FUN_8001f4bc();
        o->step++;
        MOVIE_PLAY_STATE = 1;
        MOVIE_ID = 4;
        FUN_800171b8(1, DAT_8001d6a4);
        break;
    case 12:
        if (MOVIE_PLAY_STATE != 0) break;
        DRAW_FROZEN = 0;
        GAME_FADE_SCREEN_CONTROL = 4;
        startAreaBgm();
        o->step++;
        break;
    case 13:
        if (GAME_FADE_SCREEN_CONTROL != 0) break;
        DAT_8009c93f = 0;
        DAT_8009c93e = 0;
        DAT_8009c942 = 0;
        o->step = 9;
        break;
    }
}
#else
#include "TOBJ.H"
typedef void (*Fn)(TObj *);
typedef struct { short s0, s2; } S2;
extern unsigned char GAME_DISABLE_SELECT_MENU[];
extern unsigned char GAME_AREA00_INTRO_PHASE, DAT_8009cda6, GVARS_PLAYER_LANDED, DAT_8009cdc0, DAT_8009ce0b, DAT_800a60da;
extern unsigned char DAT_8009cfed, GVARS_PLAYER_HURT_STATE, DAT_8009cda8, DAT_8009c93f, GAME_FADE_SCREEN_CONTROL, GVARS_FADE_EFFECT;
extern unsigned char DAT_8009d13f, DAT_8009c93e, DAT_8009c942;
extern signed char GAME_PLAYER_MODE;
extern unsigned short GAME_SELECTED_SECTION;
extern unsigned short GAME_SELECTED_SPAWN_POINT[];
extern unsigned char A00_SCROLL_CONTROLLER_MODE_BY_SECTION[];
extern Fn A00_SCROLL_CONTROLLER_HANDLERS[];
extern short PLAYER_H_WHOLE, PLAYER_Y_WHOLE, PLAYER_D_WHOLE;
extern short DRAW_FROZEN;
extern unsigned char MOVIE_PLAY_STATE, MOVIE_ID;
extern int DAT_800a609c;
extern S2 *PLAYER_H;
extern char DAT_8001d6a4[];
extern unsigned int stepScrollReturnY(TObj *);
extern unsigned int stepScrollClearX(TObj *);
extern void cameraFollowPlayerX(TObj *);
extern void syncObjectTargetY(TObj *);
extern void updateCameraScroll(TObj *);
extern void setEventComplete(int, int);
extern void stepPlayerXToward(int);
extern int tryStartItemInteraction(TObj *, int, int);
extern void markSectionVisited(void);
extern void updateCameraFollow(TObj *);
extern void cameraEventScrollHandler(TObj *);
extern void FUN_8001f110(int);
extern void FUN_8001f4bc(void);
extern void FUN_800171b8(int, char *);
extern void startAreaBgm(void);

/* Camera of area 0 during the change between its scrolling sections. */
void updateA00ScrollController(TObj *o)
{
    unsigned short f, t;

    switch (o->step) {
    case 0:
        f = o->animFrame;
        o->animFrame = 0x4b0;
        t = o->animTimer;
        o->visible = 0;
        ((unsigned char *)o)[0x70] = 0;
        ((unsigned char *)o)[0x71] = 0;
        ((unsigned char *)o)[0x72] = 0;
        ((unsigned char *)o)[0x73] = 0;
        ((unsigned short *)&o->h)[1] = f;
        ((unsigned short *)&o->h)[0] = t;
        o->step++;
    case 1:
        if (GAME_DISABLE_SELECT_MENU[0] != 0) {
            if (stepScrollReturnY(o) & stepScrollClearX(o)) GAME_DISABLE_SELECT_MENU[0] = 0;
            break;
        }
        o->subtype = 1;
        o->step++;
        if (GAME_AREA00_INTRO_PHASE == 3 || DAT_8009cda6 == 0xff) {
            o->subtype = 0;
            o->animFrame = ((unsigned short *)&o->h)[1];
            break;
        }
        if (GAME_AREA00_INTRO_PHASE == 1) GAME_AREA00_INTRO_PHASE = 2;
        break;
    case 2:
        if (GVARS_PLAYER_LANDED != 0) o->step++;
        cameraFollowPlayerX(o);
        *(unsigned char *)&o->d3c = 0;
        syncObjectTargetY(o);
        updateCameraScroll(o);
        break;
    case 3:
        {
            unsigned char v = A00_SCROLL_CONTROLLER_MODE_BY_SECTION[GAME_SELECTED_SECTION];
            o->state = 0;
            o->step = v;
        }
        break;
    case 4:
        A00_SCROLL_CONTROLLER_HANDLERS[o->subtype](o);
        switch (GAME_SELECTED_SPAWN_POINT[0]) {
        case 0:
        case 1:
            if (DAT_8009ce0b != 0 && DAT_800a60da == 2 && (unsigned)(*(unsigned short *)&PLAYER_H_WHOLE - 0x400) < 0x18) {
                stepPlayerXToward(0x40c);
                if (PLAYER_D_WHOLE >= 0x2e) {
                    if (!tryStartItemInteraction(o, 2, 2)) break;
                    DAT_800a609c = 1;
                    o->step = 8;
                    break;
                }
            }
            if (PLAYER_H_WHOLE >= 0x4a2 && PLAYER_Y_WHOLE >= -0x3c) {
                if (!tryStartItemInteraction(o, 2, 0)) break;
                DAT_800a609c = 1;
                goto s8;
            }
            if (o->subtype == 1) break;
            if (PLAYER_H_WHOLE < 0x4ed) break;
            if (PLAYER_Y_WHOLE >= -0x95) break;
            GAME_SELECTED_SECTION = 1;
            markSectionVisited();
            o->state = 0;
            o->step++;
            break;
        case 2:
            if (DAT_8009cdc0 == 1) setEventComplete(0x1c, 0);
            GAME_SELECTED_SPAWN_POINT[0] = 0;
            break;
        default:
            GAME_SELECTED_SPAWN_POINT[0] = 0;
            break;
        }
        break;
    case 5:
        GAME_SELECTED_SPAWN_POINT[0] = 0;
        A00_SCROLL_CONTROLLER_HANDLERS[o->subtype](o);
        if (PLAYER_H_WHOLE < 0x4ec) {
            o->state = 0;
            o->step--;
            GAME_SELECTED_SECTION = 0;
            markSectionVisited();
            break;
        }
        if (PLAYER_H_WHOLE >= 0xa46 && PLAYER_Y_WHOLE >= -0x122) {
            if (tryStartItemInteraction(o, 2, 0)) o->step = 8;
            break;
        }
        if (PLAYER_H_WHOLE >= 0x9dd && PLAYER_Y_WHOLE < -0x18f) {
            GAME_SELECTED_SECTION = 2;
            o->step++;
            break;
        }
        {
        int k = DAT_8009cfed;
        if (k != 1) break;
        if (PLAYER_H_WHOLE < 0x938) break;
        if (PLAYER_Y_WHOLE < -0x64) break;
        if (tryStartItemInteraction(o, 2, 1)) {
            DAT_800a609c = k;
            o->step = 8;
        }
        }
        break;
    case 6:
        updateCameraFollow(o);
        if (PLAYER_Y_WHOLE < -0x2ed) {
            GAME_SELECTED_SPAWN_POINT[0] = 2;
            o->step++;
            break;
        }
        if (PLAYER_H_WHOLE >= 0x9dc) break;
        GAME_SELECTED_SECTION = 1;
        markSectionVisited();
        o->step--;
        break;
    case 7:
        updateCameraFollow(o);
        if (PLAYER_Y_WHOLE < -0x559 && PLAYER_D_WHOLE == 0x1c2 && PLAYER_H_WHOLE < 0x88c) {
            if (!tryStartItemInteraction(o, 2, 1)) break;
            o->step = 8;
            o->state = 0;
            break;
        }
        if (PLAYER_Y_WHOLE < -0x2ed) break;
        GAME_SELECTED_SPAWN_POINT[0] = 0;
        o->step--;
        break;
    case 8:
        cameraEventScrollHandler(o);
        break;
    case 9:
        A00_SCROLL_CONTROLLER_HANDLERS[o->subtype](o);
        if (GVARS_PLAYER_HURT_STATE != 0) break;
        {
        short k = PLAYER_H_WHOLE;
        unsigned short u = k;
        if (k < 0x78) {
            if (tryStartItemInteraction(o, 2, 0)) o->step = 8;
            break;
        }
        if ((unsigned short)(u - 0xf0) < 0x3c) {
            if (PLAYER_Y_WHOLE < -0x40) break;
            if (DAT_8009cda8 != 0) break;
            DAT_8009c93f = 1;
            FUN_8001f110(1);
            GAME_FADE_SCREEN_CONTROL = 3;
            GVARS_FADE_EFFECT = 0;
            o->step = 0xb;
            break;
        }
        if (k < 400) break;
        if (tryStartItemInteraction(o, 2, 1)) o->step = 8;
        }
        break;
    case 10:
        A00_SCROLL_CONTROLLER_HANDLERS[o->subtype](o);
        if (PLAYER_H_WHOLE < 0x29 && PLAYER_Y_WHOLE >= -0x126) {
            if (!tryStartItemInteraction(o, 2, 0)) break;
        s8:
            o->step = 8;
            o->state = 0;
            break;
        }
        if (DAT_8009d13f != 0) {
            if (PLAYER_H_WHOLE < 0x374) break;
            if (PLAYER_Y_WHOLE < -0x167) break;
            if (tryStartItemInteraction(o, 2, 1)) o->step = 8;
            break;
        }
        if (GAME_PLAYER_MODE == 3) break;
        if (PLAYER_H_WHOLE < 0x373) break;
        PLAYER_H->s2 = 0x373;
        break;
    case 11:
        if (GAME_FADE_SCREEN_CONTROL != 1) break;
        DAT_8009cda8 = 0xff;
        DRAW_FROZEN = 2;
        FUN_8001f4bc();
        o->step++;
        MOVIE_PLAY_STATE = 1;
        MOVIE_ID = 4;
        FUN_800171b8(1, DAT_8001d6a4);
        break;
    case 12:
        if (MOVIE_PLAY_STATE != 0) break;
        DRAW_FROZEN = 0;
        GAME_FADE_SCREEN_CONTROL = 4;
        startAreaBgm();
        o->step++;
        break;
    case 13:
        if (GAME_FADE_SCREEN_CONTROL != 0) break;
        DAT_8009c93f = 0;
        DAT_8009c93e = 0;
        DAT_8009c942 = 0;
        o->step = 9;
        break;
    }
}
#endif
