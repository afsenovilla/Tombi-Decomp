// FUNC 80019f98 284 MAIN0
// MATCHING 80019f98 284
// VERSION SLPM_80165 slpm80165 80019C94 252
#if defined(VERSION_SLPM_80165)
// Demo version of PAL main0 80019F98 (gameplayStateDispatcher.c): no mode 5 handler and no game-over mode 8.
extern unsigned short *TASK_C;
extern short PENDING_STATE;
extern short PENDING_STEP;
extern unsigned char D_1F8001CE;
extern void debugSelectHandler(void), gameplayMainHandler(void), areaMode2Handler(void), inventoryScreenHandler(void), areaMode4Handler(void), areaMode5Handler(void), areaMode6Handler(void), areaTransitionHandler(void), transitionToGameOver(void);

/* Runs the current step of play: debug menu, one of the area modes, inventory, change of area or game
 * over. */
void gameplayStateDispatcher(void)
{
    short *p;
    short a, b;
    switch (TASK_C[0x4c / 2]) {
    case 0: debugSelectHandler(); break;
    case 1: gameplayMainHandler(); break;
    case 2: areaMode2Handler(); break;
    case 3: inventoryScreenHandler(); break;
    case 4: areaMode4Handler(); break;
    case 6: areaMode6Handler(); break;
    case 7: areaTransitionHandler(); break;
    }
    a = PENDING_STATE;
    if (-1 < a && D_1F8001CE != 0) {
        PENDING_STATE = -1;
        TASK_C[0x4c / 2] = a;
        TASK_C[0x4e / 2] = PENDING_STEP;
    }
}
#else
extern unsigned short *TASK_C;
extern short PENDING_STATE;
extern short PENDING_STEP;
extern unsigned char LOAD_COMPLETE_SYM;
extern void debugSelectHandler(void), gameplayMainHandler(void), areaMode2Handler(void), inventoryScreenHandler(void), areaMode4Handler(void), areaMode5Handler(void), areaMode6Handler(void), areaTransitionHandler(void), transitionToGameOver(void);

/* Runs the current step of play: debug menu, one of the area modes, inventory, change of area or game
 * over. */
void gameplayStateDispatcher(void)
{
    short *p;
    short a, b;
    switch (TASK_C[0x4c / 2]) {
    case 0: debugSelectHandler(); break;
    case 1: gameplayMainHandler(); break;
    case 2: areaMode2Handler(); break;
    case 3: inventoryScreenHandler(); break;
    case 4: areaMode4Handler(); break;
    case 5: areaMode5Handler(); break;
    case 6: areaMode6Handler(); break;
    case 7: areaTransitionHandler(); break;
    case 8: transitionToGameOver();
    }
    a = PENDING_STATE;
    if (-1 < a && LOAD_COMPLETE_SYM != 0) {
        PENDING_STATE = -1;
        TASK_C[0x4c / 2] = a;
        TASK_C[0x4e / 2] = PENDING_STEP;
    }
}
#endif
