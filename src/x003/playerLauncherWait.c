// FUNC 8011b6f4 380 X003
// MATCHING 8011b6f4 380
#include "spad.h"
#include "TOBJ.H"
extern unsigned char PLAYER;
extern void *D_80139864[];
extern unsigned short D_8007A1F0[];
extern void FUN_8001fe6c(TObj *); /* AnimLoadDuration */
extern void playerLauncherTurnToward(TObj *, int, int);

/* Checks if the player is near enough to the object. */
static __inline__ int near(TObj *o, short x, short w)
{
    int d;

    if (PLAYER == 2) return 0;
    d = (*(unsigned short*)((char*)&SPAD.i170 + 2)) - (unsigned short)o->d->p.whole + 0x2d;
    if ((unsigned short)d >= 0x5b) return 0;
    d = (*(unsigned short*)((char*)&SPAD.i168 + 2)) - (unsigned short)o->h->p.whole + x;
    if ((d & 0xffff) > w) return 0;
    d = (*(unsigned short*)((char*)&SPAD.i16c + 2)) - (unsigned short)o->y.p.whole + 0x6e;
    return (d & 0xffff) < 0xaf;
}

/* The launcher waits until the player is near. */
void playerLauncherWait(TObj *o)
{
    switch (o->state) {
    case 0:
        o->ba7 = 0;
        o->b0a = 7;
        o->wac = 0;
        o->state++;
        o->anim = D_80139864[0];
        FUN_8001fe6c(o);
        break;
    case 1:
        playerLauncherTurnToward(o, 1, 0);
        if (near(o, 0x60, 0xc0)) {
            o->state = 0;
            o->step++;
        }
        o->ba7 += 2;
        if (o->ba7 > 0x80) o->ba7 = 0;
        { short v = (short)D_8007A1F0[o->ba7] >> 6; o->ba6 = v; }
        break;
    }
}
