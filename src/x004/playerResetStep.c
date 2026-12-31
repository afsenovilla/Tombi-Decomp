// FUNC 800ef150 92 X004
// MATCHING 800ef150 92
extern void FUN_8001e5f4(int, int); /* SfxPlay3 */
extern char *PLAYER_EXT;

/* Returns the player to standing, with the landing sound. */
void playerResetStep(char *o)
{
    FUN_8001e5f4(0x1c, 0x7f);
    PLAYER_EXT[8] = 0;
    o[0xa7] = 0;
    o[0xac] = 0;
    o[0x9c] = 0;
    o[0x9e] = 0;
    o[0xaa] = 0;
    o[5] = 0;
    o[6] = 0;
}
