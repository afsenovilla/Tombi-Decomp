// FUNC 801368d4 292 X001
// MATCHING 801368d4 292
#include "spad.h"
#include "TOBJ.H"

extern unsigned short GAME[], GAME_SELECTED_SECTION;
extern void *D_8013DDE4[];
extern char D_8013E004[];
extern char D_8013E00C[];
extern char D_8013E02C[];
extern char D_8013E034[];
static void *D_8013DE3C[4] = {
    D_8013E004, D_8013E00C, D_8013E02C, D_8013E034,
};
extern TObj *allocObjectLayer2(void);
extern void AnimLoadDuration(TObj *);

/* Creates a caught forest dwarf next to the player. */
void spawnCaughtForestDwarf(short x, short y, short z)
{
    TObj *o = allocObjectLayer2();

    if (o != 0) {
        o->active = 1;
        o->type = 0x16;
        o->a.raw = x << 16;
        o->y.raw = y << 16;
        o->b.raw = z << 16;
        o->subtype = 0;
        o->w1e = 1;
        o->d8c = 0;
        if (GAME[0] == 1
 && GAME_SELECTED_SECTION < 2) {
            o->d3c = ((int*)&SPAD.i2d0)[0];
            o->anim = D_8013DE3C[0];
        } else {
            o->d3c = ((int*)&SPAD.i2e4)[0];
            o->anim = D_8013DDE4[0];
        }
        o->b0d = 0;
        o->b0a = 2;
        AnimLoadDuration(o);
        o->b04 = 2;
        o->step = 3;
        o->state = 0;
        o->category |= 0x80;
    }
}
