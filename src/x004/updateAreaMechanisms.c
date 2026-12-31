// FUNC 8011b7c4 1868 X004
// MATCHING 8011b7c4 1868
#include "spad.h"
#include "gcd.h"
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"
#include "gamestate.h"

extern unsigned short SPAWN_AXIS_SWAP;
extern void ObjListPush_1F800224(TObj *);
extern void ObjFreeDup(TObj *);
extern void playSFX(int);
extern void setEventStarted(int, int, int);
extern void setEventComplete(int, int);
extern int stepAreaSwitch(TObj *);
extern int stepAreaSwitchB(TObj *);
extern void stepAreaRotatingPart(TObj *);
extern void stepAreaEventDoor(TObj *);

/* Handler of the switches, doors and moving parts of the area. */
void updateAreaMechanisms(TObj *o)
{
    int r;
    short *p;

    switch (o->b04) {
    case 0:
        o->b04++;
        o->d84 = 0;
        o->d8c = 0;
        switch (o->animFrame) {
        case 0:
            o->d88 = 0;
            break;
        case 1:
            o->d88 = 0x400;
            break;
        case 2:
            o->d88 = 0x800;
            break;
        }
        if (o->subtype == 0x16 || o->subtype == 0x17)
            *(signed char *)&o->b0f = -2;
        else
            o->b0f = 4;
        o->b6b = 0;
        break;
    case 1:
        o->visible = 1;
        ObjListPush_1F800224(o);
        switch (o->subtype) {
        case 4:
            if (SPAWN_AXIS_SWAP & 1) break;
            r = stepAreaSwitch(o);
            if (GCD.bd0da) {
                if (r == 2 && (*(short*)((char*)&SPAD.i170 + 2)) == 0x384) {
                    if (GCD.bcdd7 == 0xff) {
                        o->b6b = 1;
                    } else {
                        o->substep = 4;
                        o->wac = 0x33;
                    }
                }
            } else {
                if (r == 1 && (*(short*)((char*)&SPAD.i170 + 2)) == 0x384) {
                    o->state = 0;
                    if (GCD.bcdd7 == 0) {
                        o->substep = 1;
                        o->wac = 0x33;
                    }
                }
            }
            if (r == 2 && o->b6b == 1) playSFX(0x7e);
            break;
        case 2:
        case 6:
        case 14:
        case 16:
        case 18:
            if (stepAreaSwitch(o) == 2) playSFX(0x7e);
            break;
        case 20:
            if (GAME.selectedSection == 2 && stepAreaSwitch(o) == 2) playSFX(0x7e);
            break;
        case 3:
        case 5:
        case 7:
        case 15:
        case 17:
        case 19:
        case 21:
            stepAreaRotatingPart(o);
            break;
        case 0:
            if (SPAWN_AXIS_SWAP & 1) break;
            p = &(*(short*)((char*)&SPAD.i170 + 2));
            if (*p >= 0x384) break;
            r = stepAreaSwitchB(o);
            if (r == 1 && *p == 0x32a) {
                if ((*(unsigned char*)((char*)&PLAYER.obj.waa + 1)) == 1) {
                    if (GCD.bcdcd == 0xff) break;
                    o->substep = 4;
                } else {
                    o->state = 0;
                    if (GCD.bcdcd != 0) break;
                    o->substep = 1;
                }
                o->wac = 0x29;
                break;
            }
            if (r == 2) playSFX(0x80);
            break;
        case 10:
            if (!(SPAWN_AXIS_SWAP & 1)) break;
            r = stepAreaSwitchB(o);
            if (r == 1 && (*(short*)((char*)&SPAD.i170 + 2)) == 0x546) {
                if ((*(unsigned char*)((char*)&PLAYER.obj.waa + 1)) == 2) {
                    if (GCD.bcdce == 0xff) break;
                    o->substep = 4;
                } else {
                    o->state = 0;
                    if (GCD.bcdce != 0) break;
                    o->substep = 1;
                }
                o->wac = 0x2a;
                break;
            }
            if (r == 2) playSFX(0x81);
            break;
        case 8:
            if (SPAWN_AXIS_SWAP & 1) break;
            r = stepAreaSwitchB(o);
            if (GCD.bd0d9) {
                if (r == 2 && (*(short*)((char*)&SPAD.i170 + 2)) == 0x1c2) {
                    if (GCD.bcddb == 0xff) {
                        o->b6b = 1;
                    } else {
                        o->substep = 4;
                        o->wac = 0x37;
                    }
                }
            } else {
                if (r == 1 && (*(short*)((char*)&SPAD.i170 + 2)) == 0x1c2) {
                    o->state = 0;
                    if (GCD.bcddb == 0) {
                        o->substep = 1;
                        o->wac = 0x37;
                    }
                }
            }
            if (r == 2 && o->b6b == 1) playSFX(0x7f);
            break;
        case 12:
            if (SPAWN_AXIS_SWAP & 1) break;
            if (stepAreaSwitchB(o) == 2) playSFX(0x7f);
            break;
        case 1:
        case 9:
        case 11:
        case 13:
            switch (o->state) {
            case 0:
                o->state = ((TObj *)o->d90)->state;
                o->d30 = 0;
                if (o->state == 3) {
                    o->d30 = 0;
                    o->h->p.whole += 0x20;
                }
                break;
            case 1:
                o->h->raw += 0x18000;
                o->d30 += 0x18000;
                if ((o->d30 >> 16) >= 0x20) o->state++;
                break;
            case 2:
                break;
            case 3:
                o->h->raw += -0x18000;
                o->d30 += -0x18000;
                if ((o->d30 >> 16) < -0x1f) o->state++;
                break;
            case 4:
                o->state = ((TObj *)o->d90)->state;
                break;
            }
            break;
        case 22:
        case 23:
            stepAreaEventDoor(o);
            break;
        }
        switch (o->substep) {
        case 0:
            break;
        case 1:
            ((unsigned char*)&GVARS.b3f)[0] = 1;
            ((unsigned char*)&GVARS.b42)[0] = 1;
            ((unsigned char*)&GVARS.b3e)[0] = 1;
            o->timer = 300;
            o->substep++;
            setEventStarted(o->wac, 0, 0);
            break;
        case 3:
            ((unsigned char*)&GVARS.b3f)[0] = 0;
            ((unsigned char*)&GVARS.b42)[0] = 0;
            ((unsigned char*)&GVARS.b3e)[0] = 0;
            o->substep = 0;
            break;
        case 4:
            ((unsigned char*)&GVARS.b3f)[0] = 1;
            ((unsigned char*)&GVARS.b42)[0] = 1;
            ((unsigned char*)&GVARS.b3e)[0] = 1;
            o->timer = 300;
            o->substep++;
            setEventComplete(o->wac, 0);
            break;
        case 2:
        case 5:
            if (--o->timer == -1) o->substep++;
            break;
        case 6:
            ((unsigned char*)&GVARS.b3f)[0] = 0;
            ((unsigned char*)&GVARS.b42)[0] = 0;
            ((unsigned char*)&GVARS.b3e)[0] = 0;
            o->substep = 0;
            o->b6b = 1;
            break;
        }
        break;
    case 2:
        break;
    case 3:
        ObjFreeDup(o);
        break;
    }
}
