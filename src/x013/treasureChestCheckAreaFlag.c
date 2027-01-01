// FUNC 80112be0 68 X013
// MATCHING 80112be0 68
extern unsigned char DAT_8009c964;
extern unsigned char GVARS_PLAYER_LANDED;
extern void fa(void);

/* Runs the falling of a treasure chest, except on plane 0x21 while the player stands on the ground. Nothing that
 * calls it has been found. */
void treasureChestCheckAreaFlag(void)
{
    if (DAT_8009c964 != 0x21 || GVARS_PLAYER_LANDED != 1) fa();
}
