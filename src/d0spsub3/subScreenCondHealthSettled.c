// FUNC 800ee818 32 D0SPSUB3
// MATCHING 800ee818 32
extern unsigned char GAME_PLAYER_HEALTH, GAME_PLAYER_MAX_HEALTH;

/* Item condition: the vitality is full. */
int subScreenCondHealthSettled(void)
{
    return GAME_PLAYER_HEALTH == GAME_PLAYER_MAX_HEALTH;
}
