// FUNC 8011b870 452 X003
// MATCHING 8011b870 452
#include "spad.h"
#include "TOBJ.H"

extern void *D_80139864[];
extern unsigned short D_8007A1F0[];
extern unsigned char PLAYER[], PLAYER_STATE[], PLAYER_SUBSTATE[], PLAYER_STEP[];
extern signed char GAME_PLAYER_MODE[];
extern void AnimLoadDuration(TObj *);
extern void playerLauncherTurnToward(TObj *, int, int);
extern int playerLauncherCheckCatch(TObj *);

/* Checks if the player is near enough to the object. */
static __inline__ int near(TObj *o)
{
    unsigned short t;
    short lim = 0xc8;
    if (PLAYER[0] == 2) return 0;
    t = (*(unsigned short*)((char*)&SPAD.i170 + 2)) - o->d->p.whole + 0x2d;
    if (t >= 0x5b) return 0;
    t = (*(unsigned short*)((char*)&SPAD.i168 + 2)) - o->h->p.whole + 0x64;
    if (t > lim) return 0;
    t = (*(unsigned short*)((char*)&SPAD.i16c + 2)) - o->y.p.whole + 0x78;
    return t <= lim - 0x10;
}

/* The object that launches the player follows them with its head and tries to catch them. */
void playerLauncherAim(TObj *o)
{
    switch (o->state) {
    case 0:
        o->state++;
        o->wac = 0;
        o->anim = D_80139864[0];
        AnimLoadDuration(o);
        break;
    case 1:
        o->ba7 += 2;
        if (o->ba7 > 0x80) o->ba7 = 0;
        { short t = (short)D_8007A1F0[o->ba7] >> 6; o->ba6 = t; }
        playerLauncherTurnToward(o, 0, 0);
        if (playerLauncherCheckCatch(o)) {
            o->b0a = 2;
            o->velH = 0x80;
            PLAYER_STATE[0] = 1;
            GAME_PLAYER_MODE[0] = 0;
            PLAYER[0] = 2;
            PLAYER_SUBSTATE[0] = 0x36;
            PLAYER_STEP[0] = 0;
            o->state = 0;
            o->step++;
        } else if (!near(o)) {
            o->step = 0;
            o->state = 0;
        }
        break;
    }
}
