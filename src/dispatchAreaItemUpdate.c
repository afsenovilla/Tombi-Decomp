// FUNC 8003e918 72 MAIN0
// MATCHING 8003e918 72
extern unsigned short GAME;
extern void a00SpawnL5Type7Child(void);
extern void FUN_8011e4ec(void);

/* Runs the current area's handler that spawns the child of layer 5 type 7 (areas 0 and 4). */
void dispatchAreaItemUpdate(void)
{
    if (GAME == 0) {
        a00SpawnL5Type7Child();
    } else if (GAME == 4) {
        FUN_8011e4ec();
    }
}
