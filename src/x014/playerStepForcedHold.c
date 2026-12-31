// FUNC 80109920 152 X014
// MATCHING 80109920 152
#include "TOBJ.H"
extern char *PLAYER_EXT;
extern void PlayerSetAnimIfChanged(TObj *, int);
extern void PlayerSetAnimIfChanged(TObj *, int);
extern void AnimAdvance(TObj *);

/* Forced step of the player: is held still. */
void playerStepForcedHold(TObj *o)
{
    switch (o->state) {
    case 0:
        o->d8c = 0;
        o->wb0 = 0;
        PLAYER_EXT[8] = 0;
        o->b69 = 0;
        o->velY = 0;
        o->velV = 0;
        *(char *)&o->wac = 0;
        o->animFrame = o->animFrame & 1;
        PlayerSetAnimIfChanged(o, 0x1e);
        o->state++;
    case 1:
        AnimAdvance(o);
    }
}
