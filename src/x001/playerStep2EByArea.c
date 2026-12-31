// FUNC 80102a08 84 X001
// MATCHING 80102a08 84
// FLAGS -O2 -G0
extern unsigned short GAME;
extern void playerStepRideSeesaw(void);
extern void FUN_8011ccd8(void);

/* Runs the player step that depends on the area, such as standing on the seesaw. */
void playerStep2EByArea(void)
{
    switch (GAME) {
    case 1:
        playerStepRideSeesaw();
        break;
    case 10:
        FUN_8011ccd8();
        break;
    }
}
