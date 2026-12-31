// FUNC 800f35e0 188 X006
// MATCHING 800f35e0 188
#include "TOBJ.H"
extern char *PLAYER_EXT;
extern unsigned char SLOPE_TILT_TABLE[];
extern void FUN_8001e5f4(int, int); /* SfxPlay3 */
extern void FUN_8001e4f0(int); /* playSFX */
extern void spawnGroundDebris(int, short, int, int);

/* Start of the weapon attack after landing, with dust on some surfaces. No caller found. */
void playerStepEntryLandDebris(TObj *o)
{
    FUN_8001e5f4(0x1c, 0x7f);
    PLAYER_EXT[8] = 0;
    o->step = 3;
    o->state = 1;
    o->ba7 = 0;
    *(char *)&o->wac = 0;
    o->b9c = 0;
    o->d8c = SLOPE_TILT_TABLE[o->wb0];
    if (o->bbe & 0x20) {
        FUN_8001e4f0(0x3e);
        spawnGroundDebris(o->h->p.whole, o->y.p.whole, o->d->p.whole, 0);
        spawnGroundDebris(o->h->p.whole, o->y.p.whole, o->d->p.whole, 0);
    }
}
