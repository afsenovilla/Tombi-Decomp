// FUNC 800f0374 220 X000
// MATCHING 800f0374 220
// VERSION SLPS_01144 x00 800F04AC 212
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"
#define B(o, k) (*(unsigned char *)((char *)(o) + (k)))
extern void probeSidesAndApplyTileResponse(TObj *, int, int);
extern TObj *PLAYER_EXT;

/* Makes the player fall when nothing supports them. Returns 1 once they fall fast. */
int func_800F04AC(TObj *o)
{
    B(o, 0xad) = 0;
    probeSidesAndApplyTileResponse(o, 0, 0);
    if ((o->b69 | o->b9c | o->b9e | o->b9f | o->bbe) == 0) {
        B(o, 0xad) = 1;
        o->velY += 0x223;
        o->y.raw += o->velY << 8;
        PLAYER_EXT->timer = 0x21;
        if (o->velY >= 0x447) {
            B(o, 0xad) = 0;
            o->velY = 0;
            o->b9c = 2;
            B(o, 0xc3) = 0;
            o->d8c = 0;
            return 1;
        }
    } else {
        o->velY = 0;
        o->b9c = 0;
    }
    return 0;
}
#else
#include "TOBJ.H"
#define B(o, k) (*(unsigned char *)((char *)(o) + (k)))
extern void probeSidesAndApplyTileResponse(TObj *, int, int);
extern TObj *PLAYER_EXT;

/* Makes the player fall when nothing supports them. Returns 1 once they fall fast. */
int playerFallIfUnsupported(TObj *o)
{
    B(o, 0xad) = 0;
    probeSidesAndApplyTileResponse(o, 0, 0);
    if ((o->b69 | o->b9c | o->b9e | o->b9f | o->bbe) == 0) {
        B(o, 0xad) = 1;
        o->velY += 0x223;
        o->y.raw += o->velY << 8;
        PLAYER_EXT->timer = 0x21;
        if (o->velY >= 0x447) {
            B(o, 0xcd) = 0;
            B(o, 0xce) = 0;
            B(o, 0xad) = 0;
            o->velY = 0;
            o->b9c = 2;
            B(o, 0xc3) = 0;
            o->d8c = 0;
            return 1;
        }
    } else {
        o->velY = 0;
        o->b9c = 0;
    }
    return 0;
}
#endif
