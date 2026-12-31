// FUNC 80124058 80 X001
// MATCHING 80124058 80
#include "TOBJ.H"
extern short boxesOverlap(TObj *, TObj *);

/* Marks a viewpoint as touched by the player. */
void lookAndSeeViewpointPlayerCollision(TObj *a, TObj *b)
{
    b->b69 = 0;
    if (boxesOverlap(a, b)) {
        *(unsigned char *)&a->da0 = 0x35;
        b->b69 = 1;
    }
}
