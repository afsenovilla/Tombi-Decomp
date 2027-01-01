// FUNC 800ee9e0 16 D0SPSUB3
// MATCHING 800ee9e0 16
extern unsigned char D_8009D0E6;

/* Item condition: the player has fewer than 5 Bunk Flowers (item 0x42, the only one that uses it), the number
 * that event 0xAB "The Phoenix's Favorite" needs. */
int subScreenCondVarD0E6Under5(void)
{
    return D_8009D0E6 < 5;
}
