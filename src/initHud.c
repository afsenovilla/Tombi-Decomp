// FUNC 80017b44 448 MAIN0
// MATCHING 80017b44 448
// VERSION SLPM_80165 slpm80165 800167F0 412
// VERSION SLPS_01144 slps01144 8001713C 412
// Ported from psx_tomba (gameinit.c, initHud); MIT licence of the original project.
#if defined(VERSION_SLPM_80165) || defined(VERSION_SLPS_01144)
// Demo version of PAL main0 80017B44 (initHud.c): only clears 0x1F8001C6 and runs initAreaScripts before the AP
// digits.
// Ported from psx_tomba (gameinit.c, initHud); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "game.h"
//INCLUDE_ASM("asm/scus_942.36/nonmatchings/main/game/gameinit", allocObjectLayer3);
















/* Resets the per-area state, starts the area's scripts and writes the digits of the points counter. */
void initHud(void)
{
    char *tmp;

    memset((u_char *)&GVARS, 0, 0x2C);
    *(s16* )0x1F8001C6 = 0;
    initAreaScripts();
    
    tmp = D_800B07AC;
    *tmp++ = (GAME.playerAP / 10000000) % 10;
    *tmp++ = (GAME.playerAP / 1000000 ) % 10;
    *tmp++ = (GAME.playerAP / 100000  ) % 10;
    *tmp++ = (GAME.playerAP / 10000   ) % 10;
    *tmp++ = (GAME.playerAP / 1000    ) % 10;
    *tmp++ = (GAME.playerAP / 100     ) % 10;
    *tmp++ = (GAME.playerAP / 10      ) % 10;
    *tmp++ = (GAME.playerAP / 1       ) % 10;
}
#else
#define SKIP_ASM
#include "common.h"
#include "game.h"
//INCLUDE_ASM("asm/scus_942.36/nonmatchings/main/game/gameinit", allocObjectLayer3);

/* Resets the per-area state, starts the area's scripts and writes the digits of the points counter. */
void initHud(void)
{
    char *tmp;

    memset((u_char *)&GVARS, 0, 0x2C);
    *(s16* )0x1F8001C6 = 0;
    GAME.fadeScreenControl = 1;
    *(s8* )0x1F8003D0 = 0;
    GAME.playerIdleState = 0;
    initAreaScripts();
    restoreAreaBgmVolume();
    
    tmp = D_800B07AC;
    *tmp++ = (GAME.playerAP / 10000000) % 10;
    *tmp++ = (GAME.playerAP / 1000000 ) % 10;
    *tmp++ = (GAME.playerAP / 100000  ) % 10;
    *tmp++ = (GAME.playerAP / 10000   ) % 10;
    *tmp++ = (GAME.playerAP / 1000    ) % 10;
    *tmp++ = (GAME.playerAP / 100     ) % 10;
    *tmp++ = (GAME.playerAP / 10      ) % 10;
    *tmp++ = (GAME.playerAP / 1       ) % 10;
}
#endif
