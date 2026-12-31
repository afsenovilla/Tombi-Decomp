// FUNC 800f18a8 24 D0SPSUB
// MATCHING 800f18a8 24
extern int GAME_AREA00_EVENT_CONTROL;

/* Item condition: a certain ability flag (0x40) is set. */
int subScreenCondFlag40(void)
{
    if (GAME_AREA00_EVENT_CONTROL & 0x40) return 1;
    return 0;
}
