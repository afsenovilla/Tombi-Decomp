// FUNC 801168a0 304 X018
// MATCHING 801168a0 304
#include "spad.h"
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"

/* A switch of the area sinks when the player stands on it. Returns 1 or 2 so that the caller starts or
 * completes the event. */
void stepAreaSwitch(TObj *o)
{
    switch (o->state) {
    case 0:
        if ((*(short*)((char*)&SPAD.i170 + 2)) <= 0)
            break;
        if ((unsigned short)(o->h->p.whole - (*(unsigned short*)((char*)&SPAD.i168 + 2)) + 0x20) > 0x40)
            break;
        if ((unsigned short)(o->y.p.whole - (*(unsigned short*)((char*)&SPAD.i16c + 2)) + 0x30) > 0x60)
            break;
        if ((*(unsigned char*)((char*)&PLAYER.obj.da0 + 2)) != 1 && (*(unsigned char*)((char*)&PLAYER.obj.da0 + 2)) == 2) {
            o->d88 = 0;
            o->state++;
        }
        break;
    case 1:
        o->d88 = (o->d88 - 0x20) & 0xfff;
        if (o->d88 <= 0xa00)
            o->state++;
        break;
    case 2:
        break;
    case 3:
        o->d88 = (o->d88 + 0x20) & 0xfff;
        if (o->d88 == 0)
            o->state++;
        break;
    case 4:
        if (GVARS.playerLanded != 0)
            o->state = 0;
        break;
    }
}
