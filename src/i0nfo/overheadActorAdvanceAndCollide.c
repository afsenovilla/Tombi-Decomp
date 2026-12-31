// FUNC 800ecc2c 68 I0NFO
// MATCHING 800ecc2c 68
#include "TOBJ.H"
extern int AnimAdvance(TObj *o);
extern void overheadCollideMapTile(TObj *o, int x, int y, int z);

/* Advances the character's animation and checks the walls of the map. */
void overheadActorAdvanceAndCollide(TObj *o)
{
    AnimAdvance(o);
    overheadCollideMapTile(o, o->h->p.whole, o->y.p.whole, o->animFrame * 2);
}
