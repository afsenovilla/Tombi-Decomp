// FUNC 80021858 572 MAIN0
// MATCHING 80021858 572
// VERSION SLPS_01144 slps01144 8002222C 572
// Ported from psx_tomba (camera.c, initPlayerAtSpawn); MIT licence of the original project.
#if defined(VERSION_SLPS_01144)
// Japanese version of PAL main0 80021858 (initPlayerAtSpawn.c): 238 -> 222.
// Ported from psx_tomba (camera.c, initPlayerAtSpawn); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "game.h"
extern int** SPAWN_TABLES[];


typedef struct {
    int x;
    int y;
    int z;
} VEC3;

extern VEC3 D_8009D2B4;






//INCLUDE_ASM("asm/scus_942.36/nonmatchings/main/render/camera", getBaseMatrix);

void func_80024BD4(u8* self);

/* Creates the player at the spawn point chosen for the current area and section. */
void initPlayerAtSpawn(void)
{
    u8* p = PLAYER;
    s16* row;
    u_int flags;
    u_int plane;

    p[0] = 3;
    if ((CURRENT_TASK)->loadGameSelected != 0) {
        GAME_PLAYER_MODE = 4;
        if (*(u_long*)&GAME.selectedArea == 0x20000) {
            GAME_SELECTED_SPAWN_POINT = 2;
        }
    }
    row = (s16*)((u8*)SPAWN_TABLES[GAME.selectedArea][GAME.selectedSection] + (u16)GAME_SELECTED_SPAWN_POINT * 8);
    *(int*)(p + 0x10) = *row++ << 16;
    *(int*)(p + 0x14) = *row++ << 16;
    *(int*)(p + 0x18) = *row << 16;
    flags = (u16)row[1];
    plane = flags >> 8;
    flags &= 1;
    *(u16*)0x1F8001C8 = flags;
    GAME.area00_fogControl = plane;
    if (flags == 0) {
        *(u8**)(p + 0x40) = p + 0x10;
        *(u8**)(p + 0x44) = p + 0x18;
    } else {
        *(u8**)(p + 0x44) = p + 0x10;
        *(u8**)(p + 0x40) = p + 0x18;
    }
    GAME.selectedPlane = (s16)(*(u16**)(p + 0x44))[1] / 90;
    {
        u8*  r = D_8007C110[GAME.selectedArea] + GAME.selectedSection * 2;
        u16* dst = (u16*)((u8*)&GAME + 0x964 + r[0] * 2);

        *dst |= 1 << r[1];
    }
    if (GAME_PLAYER_MODE == 3 || GAME.playerState == 0) {
        loadSpawnPosition(p);
        *(s16*)(p + 0x12) = *(u16*)(p + 0xDE);
        *(s16*)(p + 0x16) -= 0x104;
    } else if ((CURRENT_TASK)->loadGameSelected != 0) {
        (CURRENT_TASK)->loadGameSelected = 0;
        *(VEC3*)&PLAYER[0x10] = D_8009D2B4;
    }
}
#else
#define SKIP_ASM
#include "common.h"
#include "game.h"
extern int** SPAWN_TABLES[];


typedef struct {
    int x;
    int y;
    int z;
} VEC3;

extern VEC3 D_8009D2B4;






//INCLUDE_ASM("asm/scus_942.36/nonmatchings/main/render/camera", getBaseMatrix);

void func_80024BD4(u8* self);

/* Creates the player at the spawn point chosen for the current area and section. */
void initPlayerAtSpawn(void)
{
    u8* p = PLAYER;
    s16* row;
    u_int flags;
    u_int plane;

    p[0] = 3;
    if ((CURRENT_TASK)->loadGameSelected != 0) {
        GAME_PLAYER_MODE = 4;
        if (*(u_long*)&GAME.selectedArea == 0x20000) {
            GAME_SELECTED_SPAWN_POINT = 2;
        }
    }
    row = (s16*)((u8*)SPAWN_TABLES[GAME.selectedArea][GAME.selectedSection] + (u16)GAME_SELECTED_SPAWN_POINT * 8);
    *(int*)(p + 0x10) = *row++ << 16;
    *(int*)(p + 0x14) = *row++ << 16;
    *(int*)(p + 0x18) = *row << 16;
    flags = (u16)row[1];
    plane = flags >> 8;
    flags &= 1;
    *(u16*)0x1F8001C8 = flags;
    GAME.area00_fogControl = plane;
    if (flags == 0) {
        *(u8**)(p + 0x40) = p + 0x10;
        *(u8**)(p + 0x44) = p + 0x18;
    } else {
        *(u8**)(p + 0x44) = p + 0x10;
        *(u8**)(p + 0x40) = p + 0x18;
    }
    GAME.selectedPlane = (s16)(*(u16**)(p + 0x44))[1] / 90;
    {
        u8*  r = D_8007C110[GAME.selectedArea] + GAME.selectedSection * 2;
        u16* dst = (u16*)((u8*)&GAME + 0x964 + r[0] * 2);

        *dst |= 1 << r[1];
    }
    if (GAME_PLAYER_MODE == 3 || GAME.playerState == 0) {
        loadSpawnPosition(p);
        *(s16*)(p + 0x12) = *(u16*)(p + 0xEE);
        *(s16*)(p + 0x16) -= 0x104;
    } else if ((CURRENT_TASK)->loadGameSelected != 0) {
        (CURRENT_TASK)->loadGameSelected = 0;
        *(VEC3*)&PLAYER[0x10] = D_8009D2B4;
    }
}
#endif
