// FUNC 8011992c 800 X003
// MATCHING 8011992c 800
#include "spad.h"
#include "gv2.h"
#include "TOBJ.H"

extern char D_80139128[];
extern char D_80139178[];
extern char D_801391AC[];
extern char D_80139244[];
static void *D_80138E84[4] = {
    D_80139128, D_80139178, D_801391AC, D_80139244,
};
void AnimLoadDuration(TObj *o);
void AnimAdvance(TObj *o);
int ObjCullRegister(TObj *o);
void ObjListPush_1F800220(TObj *o);
void ObjFree(TObj *o);

/* Handler of an animated translucent sprite that exists only in one of the two states of the area. */
void updateL3Type3EObject(TObj *o)
{
    switch (o->b04) {
    case 0:
        if (!(GV2.bc3 & 4)) {
            o->b04 = 3;
            break;
        }
        o->b04++;
        if (o->b0c == 0) {
            o->b0d = 0x80;
            o->w1e = 8;
            o->d64 = 0x2000;
        } else {
            o->b0d = 0x81;
            o->w08 = 0x7811;
            o->w1e = 9;
            o->d64 = 0x1800;
        }
        o->d3c = SPAD.i2d4;
        o->anim = D_80138E84[o->b0c];
        AnimLoadDuration(o);
        break;
    case 1:
        switch (o->b0c) {
        case 0:
            o->visible = 1;
            ObjListPush_1F800220(o);
            switch (o->step) {
            case 0:
                o->step++;
                o->timer = 0x30;
                break;
            case 1:
                if (--o->timer == -1) {
                    o->timer = 0x30;
                    o->step++;
                } else {
                    o->d64 -= 0x10;
                }
                break;
            case 2:
                if (--o->timer == -1) {
                    o->timer = 0x30;
                    o->step--;
                } else {
                    o->d64 += 0x10;
                }
                break;
            }
            switch (o->state) {
            case 0:
                o->state++;
                o->w22 = 0x3c;
                break;
            case 1:
                if (--o->w22 == -1) {
                    o->w22 = 0x3c;
                    o->state++;
                } else {
                    o->y.raw -= 0x2000;
                }
                break;
            case 2:
                if (--o->w22 == -1) {
                    o->w22 = 0x3c;
                    o->state--;
                } else {
                    o->y.raw += 0x2000;
                }
                break;
            }
            break;
        case 2:
            if (ObjCullRegister(o)) {
                AnimAdvance(o);
            }
            break;
        }
        break;
    case 2:
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
