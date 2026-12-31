// FUNC 80116764 60 X006
// MATCHING 80116764 60
#include "gamestate.h"
extern void updateAreaScroll(void);
extern void a06SectionScrollStep(void);

/* Runs the camera of the section: race or normal room. */
void a06UpdateScroll(void)
{
    if (GAME.selectedSection) updateAreaScroll();
    else a06SectionScrollStep();
}
