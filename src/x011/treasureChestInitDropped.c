// FUNC 8011287c 28 X011
// MATCHING 8011287c 28
#include "TOBJ.H"

/* Sets up a treasure chest that falls. */
void treasureChestInitDropped(TObj *o)
{
    o->b0a = 2;
    o->velV = 0;
    o->d84 = 0;
    o->d88 = 0;
    o->d8c = 0;
}
