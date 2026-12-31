// FUNC 800f16f8 32 D0SPSUB
// MATCHING 800f16f8 32
extern unsigned char GAME_PLAYER_HEALTH, GAME_PLAYER_MAX_HEALTH;

/* Item condition: the vitality is full. */
int subScreenCondHealthSettled(void)
{
    return GAME_PLAYER_HEALTH == GAME_PLAYER_MAX_HEALTH;
}
