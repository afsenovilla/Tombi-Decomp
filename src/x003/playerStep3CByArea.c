// FUNC 80106f98 84 X003
// MATCHING 80106f98 84
extern unsigned short GAME;
extern void playerStepDizzy(void);
extern void FUN_8011dae0(void);

/* Step 0x3C of the player: runs the function of area 3 or 4. */
void playerStep3CByArea(void)
{
switch (GAME) {
case 3: playerStepDizzy(); break;
case 4: FUN_8011dae0(); break;
}
}
