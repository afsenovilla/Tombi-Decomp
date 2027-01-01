// FUNC 800ee670 24 D0SPSUB3
// MATCHING 800ee670 24
extern int GAME_AREA00_EVENT_CONTROL;

/* Item condition 8: bit 0x100 of the ability flags is set. No item uses this condition, and nothing else in the
 * game reads or sets the bit. */
int subScreenCondFlag100(void)
{
    if (GAME_AREA00_EVENT_CONTROL & 0x100) return 1;
    return 0;
}
