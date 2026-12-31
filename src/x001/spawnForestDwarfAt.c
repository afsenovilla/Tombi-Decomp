// FUNC 8013675c 376 X001
// MATCHING 8013675c 376
#include "spad.h"
#include "gv2.h"
#include "TOBJ.H"

extern unsigned short GAME[], GAME_SELECTED_SECTION;
extern void *D_8013DE08, *D_8013DD50;
extern TObj *allocObjectLayer2(void);
extern void AnimLoadDuration(TObj *);

/* Creates a forest dwarf at a position, unless that dwarf was already caught. */
TObj *spawnForestDwarfAt(short k, short d, short n, short x, short y, short z)
{
    TObj *o;

    if (n != 0) {
    if ((GV2.sc0 >> (n - 1)) & 1) return 0;
    o = allocObjectLayer2();
    if (o != 0) {
    o->active = 1;
    o->type = 0x16;
    o->a.raw = x << 16;
    o->y.raw = y << 16;
    o->b.raw = z << 16;
    o->animFrame = k & 1;
    o->subtype = (k >> 1) + 1;
    o->d38 = d;
    o->w1e = 1;
    o->b0c = n;
    o->d8c = 0;
    o->b0d = 0;
    o->b0a = 2;
    if (GAME[0] == 1 && GAME_SELECTED_SECTION < 2) {
        o->d3c = SPAD.i2d0;
        o->anim = D_8013DE08;
    } else {
        o->d3c = SPAD.i2e4;
        o->anim = D_8013DD50;
    }
    AnimLoadDuration(o);
    return o;
    }
    }
    return 0;
}
