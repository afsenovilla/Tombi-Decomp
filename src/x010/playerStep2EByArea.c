// FUNC 80102a08 84 X010
// MATCHING 80102a08 84
// FLAGS -O2 -G0
extern unsigned short GAME;
extern void FUN_80122f54(void);
extern void playerStepRideTurningPlank(void);

/* Step 0x2E of the player: runs the function of area 1 or 10. */
void playerStep2EByArea(void)
{
    switch (GAME) {
    case 1:
        FUN_80122f54();
        break;
    case 10:
        playerStepRideTurningPlank();
        break;
    }
}
