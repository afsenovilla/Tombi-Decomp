// FUNC 800f182c 16 D0SPSUB
// MATCHING 800f182c 16
extern unsigned char GAME_BITTEN_JUMP_KIND;

/* Item condition: one of the player's items is not in use. */
int subScreenCondNoWeapon(void)
{
    return GAME_BITTEN_JUMP_KIND == 0;
}
