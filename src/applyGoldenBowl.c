// FUNC 80026fe8 184 MAIN0
// MATCHING 80026fe8 184
// Ported from psx_tomba (inventory.c, applyGoldenBowl); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "game.h"
//INCLUDE_ASM("asm/scus_942.36/nonmatchings/main/game/inventory", removeItemFromInventory);

/* Raises the player's maximum health (16 at most), refills it and shows the Golden Bowl message. */
u8 applyGoldenBowl(void)
{
    u8 health;

    if ((u8) GAME.playerMaxHealth < 0x10U) {
        health = GAME.playerMaxHealth + GAME.bonusHealth;
        GAME.playerMaxHealth = health;
        if ((u32) (health & 0xFF) >= 0x11U) {
            GAME.playerMaxHealth = 0x10;
        }
        printInfoMessage(ITEM_GOLDENBOWL, MSG_TYPE_ITEM);
        playSFX(10);
        (u16*)PLAYER_HEALTH = GAME.playerMaxHealth;
        D_800A5432 = GAME.playerMaxHealth;
        GAME.playerHealth = GAME.playerMaxHealth;
    }
    GAME.goldenBowlState = 1;
    D_800B078C = (u8* ) &D_800121C8;
    return GAME.playerHealth;
}
