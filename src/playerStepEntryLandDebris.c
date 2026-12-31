// FUNC 800f35e0 188 X000
// MATCHING 800f35e0 188
// probably: player step entry: sfx (0x1c,0x7f), step 3 state 1, slope tilt D_801152E8, two spawnGroundDebris when bbe & 0x20; unreferenced
// VERSION SLPM_80165 x00 800F0874 168
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x000 800F35E0 (playerStepEntryLandDebris.c): Does not reset +0x8c from the per-object table.
#include "TOBJ.H"
extern char *PLAYER_EXT;
extern unsigned char SLOPE_TILT_TABLE[];
extern void FUN_8001e5f4(int, int);
extern void FUN_8001e4f0(int);
extern void FUN_800eae0c(int, short, int, int);

/* Start of a player step with a landing that raises dust. No caller found. */
void playerStepEntryLandDebris(TObj *o)
{
    FUN_8001e5f4(0x1c, 0x7f);
    PLAYER_EXT[8] = 0;
    o->step = 3;
    o->ba7 = 0;
    o->state = 1;
    *(char *)&o->wac = 0;
    o->b9c = 0;
    if (o->bbe & 0x20) {
        FUN_8001e4f0(0x3e);
        FUN_800eae0c(o->h->p.whole, o->y.p.whole, o->d->p.whole, 0);
        FUN_800eae0c(o->h->p.whole, o->y.p.whole, o->d->p.whole, 0);
    }
}
#else
#include "TOBJ.H"
extern char *PLAYER_EXT;
extern unsigned char SLOPE_TILT_TABLE[];
extern void FUN_8001e5f4(int, int);
extern void FUN_8001e4f0(int);
extern void spawnGroundDebris(int, short, int, int);

/* Start of a player step with a landing that raises dust. No caller found. */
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
#endif
