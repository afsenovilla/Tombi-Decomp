// FUNC 80117a9c 340 X009
// MATCHING 80117a9c 340
#include "gv2.h"
#include "TOBJ.H"

extern void playSFXWithPitchSlide(int, int, int, int);
extern void FUN_8001e4f0(int); /* playSFX */

/* The turning platform is up and goes back down. */
void rotatingPlaneRaisedStep(TObj *o)
{
    switch (o->state) {
    case 0:
        if (GV2.bb1 == 0) {
            o->state = 1;
            o->b6a = 3;
            o->timer = 0x20;
            o->velV = 0x100;
            break;
        }
        switch (o->b6a) {
        case 1:
            break;
        case 2:
            o->state = 2;
            o->timer = 0x40;
            o->velV = 0x100;
            playSFXWithPitchSlide(0x94, 1, -8, 0x78);
            FUN_8001e4f0(0x92);
            break;
        }
        break;
    case 1:
        o->y.raw += o->velV << 8;
        if (--o->timer == -1) {
            o->step = 0;
            o->state = 0;
        }
        break;
    case 2:
        o->y.raw += o->velV << 8;
        if (--o->timer == -1) {
            o->step = 2;
            o->state = 0;
        }
        break;
    }
}
