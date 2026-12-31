// FUNC 80135850 452 X001
// MATCHING 80135850 452
#include "player.h"
#include "TOBJ.H"
#include "gamestate.h"

extern char MOVE_TABLE_0[];
extern void *D_8013DDF0[], *D_8013DDF4[];
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern void applyFrameVelocityX(TObj *);

/* The forest dwarf wanders or stands still, by the area. */
void stepForestDwarfWander(TObj *o)
{
    switch (o->step) {
    case 0:
        if (GAME.selectedArea == 1 && GAME.selectedSection < 2) break;
        switch (o->state) {
        case 0:
            o->timer = 0x3c;
            o->movetab = MOVE_TABLE_0;
            o->anim = D_8013DDF0[0];
            AnimLoadDuration(o);
            o->state++;
        case 1:
            AnimAdvance(o);
            applyFrameVelocityX(o);
            if (--o->timer <= 0) {
                o->anim = D_8013DDF4[0];
                AnimLoadDuration(o);
                o->state++;
            }
            break;
        case 2:
            if (AnimAdvance(o)) {
                o->state = 0;
                o->animFrame ^= 1;
            }
            break;
        }
        break;
    case 1:
        if (GAME.selectedArea == 1 && GAME.selectedSection < 2) break;
        if (o->state == 0) {
            o->b6b = o->animFrame;
            o->animFrame = o->h->p.whole > (*(Fix16 **)&PLAYER.obj.h)->p.whole;
            o->anim = D_8013DDF4[0];
            AnimLoadDuration(o);
            o->state++;
        }
        break;
    }
}
