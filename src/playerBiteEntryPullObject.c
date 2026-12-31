// FUNC 80104040 144 X000
// MATCHING 80104040 144
// probably: player bite-attach entry (anim 0xD, impact effect 2, wac 3): moves the bitten object to the player, state 2; unreferenced
#include "TOBJ.H"
extern TObj *BITTEN_OBJECT;
extern void PlayerSetAnimIfChanged(TObj *, int);
extern void spawnImpactEffect(int, int, int, int);

/* Starts holding a bitten object with an impact effect, moving it to the player. No caller found. */
void playerBiteEntryPullObject(TObj *o)
{
    TObj *p;
    o->timer = 0;
    PlayerSetAnimIfChanged(o, 0xd);
    spawnImpactEffect(2, o->a.p.whole, o->y.p.whole, o->b.p.whole);
    *(char *)((char *)o + 0xac) = 3;
    o->b9c = 0;
    p = BITTEN_OBJECT;
    o->velX = 0;
    o->velY = 0;
    p->h->p.whole = o->h->p.whole;
    *(short *)((char *)p + 0x16) = o->y.p.whole + *(short *)((char *)p + 0x70);
    o->state = 2;
}
