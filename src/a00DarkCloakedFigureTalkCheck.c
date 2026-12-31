// FUNC 80136bc0 288 X000
// MATCHING 80136bc0 288
// VERSION SLPM_80165 x00 8012AE1C 260
// VERSION SLPS_01144 x00 80135288 268
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x000 80136BC0 (a00DarkCloakedFigureTalkCheck.c): fixed pad bit 0x20, no GAME_PLAYER_MODE test.
#include "spad.h"
#include "player.h"
typedef struct Q { char p0[0x16]; short y; } Q;
typedef struct R { char p0[2]; unsigned short w2; } R;
typedef struct O { char p0[0x1c]; unsigned short w1c; char p1[2]; Q *q; } O;
extern signed char GAME_PLAYER_MODE;
extern char D_800A60F8;

/* Returns 1 when the player stands in front of the dark cloaked figure and presses the button to talk. */
int a00DarkCloakedFigureTalkCheck(O *o)
{
    int r = 0;
    if (o->q->y < -500) {
        if (PLAYER.obj.y.p.whole != -0x2e3)
            goto end;
        if ((short)(*(R **)&PLAYER.obj.h)->w2 < 0xbf9)
            goto end;
        if (o->w1c) {
            r = 1; goto end2;
        }
    } else {
        if (PLAYER.obj.b04 == 5)
            goto end;
        if (PLAYER.obj.y.p.whole < -0x12b)
            goto end;
        if ((unsigned short)((*(R **)&PLAYER.obj.h)->w2 - 0xa1a) >= 0x28)
            goto end;
        if (o->w1c) {
            r = 1;
            goto end;
        }
    }
    if (SPAD.s1fc & 0x20) {
        r = 1;
        D_800A60F8 = 0;
        o->w1c = 1;
    }
end:
    return r;
end2:
    return r;
}
#elif defined(VERSION_SLPS_01144)
#if defined(VERSION_SLPS_01144)
#include "spad.h"
#include "player.h"
typedef struct Q { char p0[0x16]; short y; } Q;
typedef struct R { char p0[2]; unsigned short w2; } R;
typedef struct O { char p0[0x1c]; unsigned short w1c; char p1[2]; Q *q; } O;
extern signed char GAME_PLAYER_MODE;
extern char D_800A60F8;

/* Returns 1 when the player stands in front of the dark cloaked figure and presses the button to talk. */
int func_80135288(O *o)
{
    int r = 0;
    if (o->q->y < -500) {
        if (PLAYER.obj.y.p.whole != -0x2e3)
            goto end;
        if ((short)(*(R **)&PLAYER.obj.h)->w2 < 0xbf9)
            goto end;
        if (o->w1c) {
            r = 1; goto end2;
        }
    } else {
        if (PLAYER.obj.b04 == 5)
            goto end;
        if (PLAYER.obj.y.p.whole < -0x12b)
            goto end;
        if ((unsigned short)((*(R **)&PLAYER.obj.h)->w2 - 0xa1a) >= 0x28)
            goto end;
        if (o->w1c) {
            r = 1;
            goto end;
        }
    }
    if (SPAD.s1fc & SPAD.s3c8) {
        r = 1;
        D_800A60F8 = 0;
        o->w1c = 1;
    }
end:
    return r;
end2:
    return r;
}
#endif
#else
#include "spad.h"
#include "player.h"
typedef struct Q { char p0[0x16]; short y; } Q;
typedef struct R { char p0[2]; unsigned short w2; } R;
typedef struct O { char p0[0x1c]; unsigned short w1c; char p1[2]; Q *q; } O;
extern signed char GAME_PLAYER_MODE;
extern char D_800A60F8;

/* Returns 1 when the player stands in front of the dark cloaked figure and presses the button to talk. */
int a00DarkCloakedFigureTalkCheck(O *o)
{
    int r = 0;
    if (o->q->y < -500) {
        if (PLAYER.obj.y.p.whole != -0x2e3)
            goto end;
        if ((short)(*(R **)&PLAYER.obj.h)->w2 < 0xbf9)
            goto end;
        if (o->w1c) {
            r = 1; goto end2;
        }
    } else {
        if (PLAYER.obj.b04 == 5)
            goto end;
        if (PLAYER.obj.y.p.whole < -0x12b)
            goto end;
        if ((unsigned short)((*(R **)&PLAYER.obj.h)->w2 - 0xa1a) >= 0x28)
            goto end;
        if (o->w1c) {
            r = 1;
            goto end;
        }
    }
    if (GAME_PLAYER_MODE == 1 && (SPAD.s1fc & SPAD.s3c4)) {
        r = 1;
        D_800A60F8 = 0;
        o->w1c = 1;
    }
end:
    return r;
end2:
    return r;
}
#endif
