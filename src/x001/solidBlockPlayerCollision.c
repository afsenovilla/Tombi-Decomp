// FUNC 80125074 48 X001
// MATCHING 80125074 48
#include "TOBJ.H"

extern int playerPushOutOfObjectBox(TObj *a, TObj *b);

/* Collision of the player with a solid block. */
void solidBlockPlayerCollision(TObj *a, TObj *b)
{
    if (b->subtype == 0)
        playerPushOutOfObjectBox(a, b);
}
