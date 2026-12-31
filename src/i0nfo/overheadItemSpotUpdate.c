// FUNC 800ee26c 596 I0NFO
// MATCHING 800ee26c 596
#include "TOBJ.H"
#include "raw7.h"
extern void func_8001FE6C(TObj *o); /* AnimLoadDuration */
extern void func_800202B4(TObj *o); /* ObjCullRegister */
extern void overheadItemSpotCheckStep(TObj *o);
extern unsigned char D_8009D064[];
extern signed char GAME_PLAYER_MODE;
extern unsigned short PLAYER_Y;
extern void *PLAYER_H;
extern unsigned char D_800A60A3;
typedef struct { short on; unsigned short x, y; short w, h, pad; } Area93C;
extern Area93C OVERHEAD_ITEM_SPOT_RECTS[];
extern void *OVERHEAD_ITEM_SPOT_TAKEN_ANIM;

/* Shows the spot only while the player is in its room, and runs its current step. */
void overheadItemSpotUpdate(TObj *o)
{
    Area93C *a;
    unsigned char s;
    func_800202B4(o);
    o->visible = 0;
    o->b6b = 0;
    a = &OVERHEAD_ITEM_SPOT_RECTS[o->b0c];
    if (a->on != 0) {
        unsigned short *hp = (unsigned short *)PLAYER_H; int d;
        do { } while (0);
        if ((unsigned short)(d = hp[1] - a->x) < a->w
            && (unsigned short)(d = PLAYER_Y - a->y) < a->h) {
            o->b6b = 1;
            o->visible = 1;
        }
    } else {
        o->b6b = o->visible = D_800A60A3 != 0;
    }
    switch (o->step) {
    case 0:
        overheadItemSpotCheckStep(o);
        break;
    case 1:
        s = o->state;
        switch (s) {
        case 0:
            o->state = s + 1;
        case 1:
            o->anim = OVERHEAD_ITEM_SPOT_TAKEN_ANIM;
            func_8001FE6C(o);
            o->b68 = 0;
            o->state++;
        case 2:
            ((TObj *)PTR(o, 0x94))->visible = o->visible;
            if (o->b68 != 0) {
                D_8009D064[o->b0c] = 2;
            }
            o->b68 = 0;
            break;
        }
        break;
    case 2:
        if (o->state == 0) {
            o->anim = OVERHEAD_ITEM_SPOT_TAKEN_ANIM;
            func_8001FE6C(o);
            o->state++;
        }
        break;
    }
    if (GAME_PLAYER_MODE == 3) {
        if (D_800A60A3 != 1 && S16(PLAYER_H, 2) >= 0x29) {
            o->b6b = 0x80;
            o->visible = 1;
        } else {
            o->b6b = 0;
            o->visible = 0;
        }
    }
}
