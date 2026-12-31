// FUNC 80031254 148 MAIN0
// MATCHING 80031254 148
extern void updatePlayer(void);
extern void FUN_800e9f60(void);
extern void FUN_800eb550(void);
extern void FUN_800eab84(void);

/* Updates the player object by its kind: the side-view one or one of the overlays' own. */
void dispatchScreenEffect(char *o)
{
    switch ((unsigned char)o[2]) {
    case 0:
        updatePlayer();
        break;
    case 1:
        FUN_800e9f60();
        break;
    case 2:
        FUN_800eb550();
        break;
    case 3:
        FUN_800eab84();
        break;
    }
}
