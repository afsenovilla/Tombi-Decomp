// FUNC 80030034 976 MAIN0
// MATCHING 80030034 976
// VERSION SLPS_01144 slps01144 800311B0 980
#if defined(VERSION_SLPS_01144)
#include "plx.h"
#include "TOBJ.H"
typedef struct { int a, y, b; } P3;
extern P3 PLAYER_POS;
extern unsigned char PLAYER;
extern TObj *ObjAlloc(void);
extern void spawnPlayerPowerAura(int a, int b, int c);

/* Creates the object of the effect. */
static __inline__ void spawn(short sub, int idx)
{
    TObj *o = ObjAlloc();
    if (o != 0) {
        o->active = 1;
        o->type = 0x4e;
        o->subtype = sub;
        o->b0c = idx;
        o->a.raw = PLAYER_POS.a;
        o->y.raw = PLAYER_POS.y;
        o->b.raw = PLAYER_POS.b;
        o->step = 0;
    }
}

/* Starts the player's power effect: the aura and the pieces that turn around the player. The exact power
 * of each number is not certain. */
void func_800311B0(short n)
{
    PLAYER = 7;
    PLX.b6104 = 2;
    switch (n) {
    case 0:
        spawnPlayerPowerAura(0, 0, 0);
        spawn(n, 1);
        break;
    case 1:
        spawnPlayerPowerAura(1, 0, 0);
        spawn(n, 5);
        spawn(n, 6);
        spawn(n, 7);
        spawn(n, 8);
        spawn(n, 9);
        spawn(n, 10);
        break;
    case 2:
        spawn(n, 0);
        spawn(n, 1);
        spawn(n, 2);
        break;
    }
}
#else
#include "plx.h"
#include "TOBJ.H"
typedef struct { int a, y, b; } P3;
extern P3 PLAYER_POS;
extern unsigned char PLAYER;
extern TObj *ObjAlloc(void);
extern void spawnPlayerPowerAura(int a, int b, int c);

/* Creates the object of the effect. */
static __inline__ void spawn(short sub, int idx)
{
    TObj *o = ObjAlloc();
    if (o != 0) {
        o->active = 1;
        o->type = 0x4e;
        o->subtype = sub;
        o->b0c = idx;
        o->a.raw = PLAYER_POS.a;
        o->y.raw = PLAYER_POS.y;
        o->b.raw = PLAYER_POS.b;
        o->step = 0;
    }
}

/* Starts the player's power effect: the aura and the pieces that turn around the player. The exact power
 * of each number is not certain. */
void spawnPlayerPowerEffect(short n)
{
    if (n != 2) PLAYER = 7;
    PLX.b6104 = 2;
    switch (n) {
    case 0:
        spawnPlayerPowerAura(0, 0, 0);
        spawn(n, 1);
        break;
    case 1:
        spawnPlayerPowerAura(1, 0, 0);
        spawn(n, 5);
        spawn(n, 6);
        spawn(n, 7);
        spawn(n, 8);
        spawn(n, 9);
        spawn(n, 10);
        break;
    case 2:
        spawn(n, 0);
        spawn(n, 1);
        spawn(n, 2);
        break;
    }
}
#endif
