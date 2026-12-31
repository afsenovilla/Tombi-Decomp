// FUNC 8011e30c 1324 X000
// MATCHING 8011e30c 1324
// VERSION SLPS_01144 x00 8011D2FC 1320
#if defined(VERSION_SLPS_01144)
#include "spad.h"
#include "gcd.h"
#include "gvars.h"
#include "TOBJ.H"
#include "player.h"
extern unsigned short PLAYER_Y_WHOLE;
extern unsigned char D_8009D13F;
extern unsigned char PLAYER_STATE;
int ObjCullRegister(TObj *o);
void a00SwingGateMechanism(TObj *o);
void ObjFreeDup(TObj *o);

/* Handler of the switches, doors and moving parts of the area. */
void func_8011D2FC_slps01144(TObj *o)
{
    switch (o->b04) {
    case 0:
        o->b04++;
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        break;
        o->ba4 = 0;
    case 1:
        if (ObjCullRegister(o)) {
            switch (o->subtype) {
            case 0:
                switch (o->state) {
                case 0:
                    if ((*(short*)((char*)&SPAD.i16c + 2)) < -0x78) break;
                    if ((unsigned short)(o->h->p.whole - (*(unsigned short*)((char*)&SPAD.i168 + 2)) + 0x40) < 0x80) o->state++;
                    break;
                case 1:
                    o->d88 = (o->d88 - 0x10) & 0xfff;
                    if (o->d88 < 0xc01) o->state++;
                    break;
                case 2:
                    break;
                }
                break;
            case 1:
                if (GCD.bce0b) a00SwingGateMechanism(o);
                break;
            case 2:
                switch (o->state) {
                case 0:
                    if ((o->state = ((TObj *)o->d90)->state) == 3) o->d88 = 0x600;
                    break;
                case 1:
                    o->d88 = (o->d88 + 0x20) & 0xfff;
                    if (o->d88 >= 0x600) o->state++;
                    break;
                case 2:
                    break;
                case 3:
                    o->d88 = (o->d88 - 0x20) & 0xfff;
                    if (o->d88 == 0) o->state = 0;
                    break;
                }
                break;
            case 3:
                if (GCD.bcfed == 1) {
                    switch (o->state) {
                    case 0:
                        if ((unsigned short)(o->h->p.whole - (*(unsigned short*)((char*)&SPAD.i168 + 2)) + 0x20) < 0x41 &&
                            (unsigned short)(o->y.p.whole - PLAYER_Y_WHOLE + 0x30) < 0x61) o->state++;
                        break;
                    case 1:
                        o->d88 = (o->d88 + 0x10) & 0xfff;
                        if (o->d88 >= 0x400) o->state++;
                        break;
                    case 2:
                        if (o->visible == 0) {
                            o->d88 = 0;
                            o->state = 0;
                        }
                        break;
                    }
                }
                break;
            case 4:
                switch (o->state) {
                case 0:
                    if ((*(unsigned short*)&PLAYER.obj.b04) == 0x300) o->state++;
                    break;
                case 1:
                    o->d88 = (o->d88 + 0x20) & 0xfff;
                    if (o->d88 >= 0x600) o->state++;
                    break;
                case 2:
                    o->state++;
                    PLAYER_STATE = 5;
                    PLAYER.obj.step = 2;
                    PLAYER.obj.state = 0;
                    PLAYER.obj.substep = 0;
                    break;
                }
                break;
            case 5:
                switch (o->state) {
                case 0:
                    o->state = ((TObj *)o->d90)->state;
                    break;
                case 1:
                    o->d88 = (o->d88 - 0x20) & 0xfff;
                    if (o->d88 < 0xa01) o->state++;
                    break;
                case 2:
                    break;
                }
                break;
            case 6:
                if (D_8009D13F) {
                    switch (o->state) {
                    case 0:
                        if ((unsigned short)(o->h->p.whole - (*(unsigned short*)((char*)&SPAD.i168 + 2)) + 0x20) < 0x41) {
                            o->d88 = 0;
                            o->state = 1;
                            if (((unsigned char*)&GVARS.playerLanded)[0] == 0) {
                                o->state = 3;
                                o->d88 = 0xa00;
                            }
                        }
                        break;
                    case 1:
                        o->d88 = (o->d88 - 0x20) & 0xfff;
                        if (o->d88 < 0xa01) o->state++;
                        break;
                    case 2:
                        break;
                    case 3:
                        o->d88 = (o->d88 + 0x20) & 0xfff;
                        if (o->d88 == 0) o->state = 0;
                        break;
                    }
                }
                break;
            case 7:
                switch (o->state) {
                case 0:
                    if ((o->state = ((TObj *)o->d90)->state) == 3) o->d88 = 0x600;
                    break;
                case 1:
                    o->d88 = (o->d88 + 0x20) & 0xfff;
                    if (o->d88 >= 0x600) o->state++;
                    break;
                case 2:
                    break;
                case 3:
                    o->d88 = (o->d88 - 0x20) & 0xfff;
                    if (o->d88 == 0) o->state = 0;
                    break;
                }
                break;
            }
        }
        break;
    case 2:
        break;
    case 3:
        ObjFreeDup(o);
        break;
    }
}
#else
#include "spad.h"
#include "gcd.h"
#include "gvars.h"
#include "TOBJ.H"
#include "player.h"
extern unsigned short PLAYER_Y_WHOLE;
extern unsigned char D_8009D13F;
extern unsigned char PLAYER_STATE;
int ObjCullRegister(TObj *o);
void a00SwingGateMechanism(TObj *o);
void ObjFreeDup(TObj *o);

/* Handler of the switches, doors and moving parts of the area. */
void updateAreaMechanisms(TObj *o)
{
    switch (o->b04) {
    case 0:
        o->b04++;
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        o->ba4 = 0;
        break;
    case 1:
        if (ObjCullRegister(o)) {
            switch (o->subtype) {
            case 0:
                switch (o->state) {
                case 0:
                    if ((*(short*)((char*)&SPAD.i16c + 2)) < -0x78) break;
                    if ((unsigned short)(o->h->p.whole - (*(unsigned short*)((char*)&SPAD.i168 + 2)) + 0x40) < 0x80) o->state++;
                    break;
                case 1:
                    o->d88 = (o->d88 - 0x10) & 0xfff;
                    if (o->d88 < 0xc01) o->state++;
                    break;
                case 2:
                    break;
                }
                break;
            case 1:
                if (GCD.bce0b) a00SwingGateMechanism(o);
                break;
            case 2:
                switch (o->state) {
                case 0:
                    if ((o->state = ((TObj *)o->d90)->state) == 3) o->d88 = 0x600;
                    break;
                case 1:
                    o->d88 = (o->d88 + 0x20) & 0xfff;
                    if (o->d88 >= 0x600) o->state++;
                    break;
                case 2:
                    break;
                case 3:
                    o->d88 = (o->d88 - 0x20) & 0xfff;
                    if (o->d88 == 0) o->state = 0;
                    break;
                }
                break;
            case 3:
                if (GCD.bcfed == 1) {
                    switch (o->state) {
                    case 0:
                        if ((unsigned short)(o->h->p.whole - (*(unsigned short*)((char*)&SPAD.i168 + 2)) + 0x20) < 0x41 &&
                            (unsigned short)(o->y.p.whole - PLAYER_Y_WHOLE + 0x30) < 0x61) o->state++;
                        break;
                    case 1:
                        o->d88 = (o->d88 + 0x10) & 0xfff;
                        if (o->d88 >= 0x400) o->state++;
                        break;
                    case 2:
                        if (o->visible == 0) {
                            o->d88 = 0;
                            o->state = 0;
                        }
                        break;
                    }
                }
                break;
            case 4:
                switch (o->state) {
                case 0:
                    if ((*(unsigned short*)&PLAYER.obj.b04) == 0x300) o->state++;
                    break;
                case 1:
                    o->d88 = (o->d88 + 0x20) & 0xfff;
                    if (o->d88 >= 0x600) o->state++;
                    break;
                case 2:
                    o->state++;
                    PLAYER_STATE = 5;
                    PLAYER.obj.step = 2;
                    PLAYER.obj.state = 0;
                    PLAYER.obj.substep = 0;
                    break;
                }
                break;
            case 5:
                switch (o->state) {
                case 0:
                    o->state = ((TObj *)o->d90)->state;
                    break;
                case 1:
                    o->d88 = (o->d88 - 0x20) & 0xfff;
                    if (o->d88 < 0xa01) o->state++;
                    break;
                case 2:
                    break;
                }
                break;
            case 6:
                if (D_8009D13F) {
                    switch (o->state) {
                    case 0:
                        if ((unsigned short)(o->h->p.whole - (*(unsigned short*)((char*)&SPAD.i168 + 2)) + 0x20) < 0x41) {
                            o->d88 = 0;
                            o->state = 1;
                            if (((unsigned char*)&GVARS.playerLanded)[0] == 0) {
                                o->state = 3;
                                o->d88 = 0xa00;
                            }
                        }
                        break;
                    case 1:
                        o->d88 = (o->d88 - 0x20) & 0xfff;
                        if (o->d88 < 0xa01) o->state++;
                        break;
                    case 2:
                        break;
                    case 3:
                        o->d88 = (o->d88 + 0x20) & 0xfff;
                        if (o->d88 == 0) o->state = 0;
                        break;
                    }
                }
                break;
            case 7:
                switch (o->state) {
                case 0:
                    if ((o->state = ((TObj *)o->d90)->state) == 3) o->d88 = 0x600;
                    break;
                case 1:
                    o->d88 = (o->d88 + 0x20) & 0xfff;
                    if (o->d88 >= 0x600) o->state++;
                    break;
                case 2:
                    break;
                case 3:
                    o->d88 = (o->d88 - 0x20) & 0xfff;
                    if (o->d88 == 0) o->state = 0;
                    break;
                }
                break;
            }
        }
        break;
    case 2:
        break;
    case 3:
        ObjFreeDup(o);
        break;
    }
}
#endif
