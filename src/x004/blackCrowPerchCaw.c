// FUNC 801256a8 368 X004
// MATCHING 801256a8 368
#include "player.h"
#include "TOBJ.H"
extern void *D_801345E0[0];
extern unsigned short BLACK_CROW_RAND_STATES[];
extern void FUN_8001fe6c(TObj *); /* AnimLoadDuration */
extern int FUN_8001f9e0(void); /* Rand */
extern void playSFX(int);

/* The black crow, on its perch, caws. */
void blackCrowPerchCaw(TObj *o)
{
    unsigned short dy;

    switch (o->substep) {
    case 0:
        o->timer = 0x74;
        o->w22 = 1;
        o->wb4 = 0;
        o->substep++;
    case 1:
        if (--o->w22 == 0) {
            o->wac = 0xb;
            o->anim = D_801345E0[0];
            FUN_8001fe6c(o);
            if (*(unsigned short *)((char *)o + 0xca) != 0) {
                playSFX(0x13);
            }
            o->w22 = 0x2e;
        }
        if (--o->timer == 0) {
            o->state = BLACK_CROW_RAND_STATES[FUN_8001f9e0() & 0xf];
            o->substep = 0;
            if (o->d->p.whole == (*(Fix16 **)&PLAYER.obj.d)->p.whole) {
                dy = (*(unsigned short*)&PLAYER.obj.y.p.whole) - o->y.p.whole;
                dy += 0x30;
                if ((unsigned short)((*(Fix16 **)&PLAYER.obj.h)->p.whole - o->h->p.whole + 0x80) < 0x100
                    && dy < 0xf8) {
                    o->state = 4;
                    o->substep = 0;
                }
            }
        }
        break;
    }
}
