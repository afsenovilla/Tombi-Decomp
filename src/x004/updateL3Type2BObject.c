// FUNC 8011aba0 388 X004
// MATCHING 8011aba0 388
#include "spad.h"
#include "TOBJ.H"
#include "gamestate.h"

extern char D_80134F4C[];
extern char D_80134F80[];
extern char D_80134FAC[];
extern char D_80134FEC[];
extern char D_80135008[];
static void *D_80134D24[5] = {
    D_80134F4C, D_80134F80, D_80134FAC, D_80134FEC,
    D_80135008,
};
extern void AnimLoadDuration(TObj *);
extern int Rand(void);
extern void playSFX(int);
extern int ObjCullRegister(TObj *);
extern void AnimAdvance(TObj *);
extern void ObjFree(TObj *);

/* Handler of an animated translucent effect with sound that repeats at random times. */
void updateL3Type2BObject(TObj *o)
{
    switch (o->b04) {
    case 0:
        switch (o->step) {
        case 0:
            o->step++;
            o->w1e = 9;
            o->b0d = 0x80;
            o->d3c = ((int*)&SPAD.i2d4)[0];
            o->anim = D_80134D24[o->subtype];
            AnimLoadDuration(o);
            o->timer = Rand() & 3;
            if ((o->animFrame >> 1) & 1) {
                if (GAME.selectedSection < 4) {
                    playSFX(0x7d);
                } else {
                    playSFX(0x85);
                }
            }
            break;
        case 1:
            if (--o->timer == -1) {
                o->step = 0;
                o->b04++;
            }
            break;
        }
        break;
    case 1:
        if (ObjCullRegister(o)) AnimAdvance(o);
        break;
    case 2:
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
