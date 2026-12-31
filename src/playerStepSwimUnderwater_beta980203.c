// VERSION BETA_980203 x00 801116E8 644
#if defined(VERSION_BETA_980203)
// Beta version of src/playerStepSwimUnderwater.c (playerStepSwimUnderwater, PAL body): the swim animation ids start at 0x15b (PAL 0x136).
#include "spad.h"
#include "TOBJ.H"
typedef struct { TObj t; char pad[10]; unsigned char bca; } PObj;
extern TObj *PLAYER_EXT;
extern void playerSetAnim(TObj *, int, int);
extern int AnimAdvance(TObj *);
extern void PlayerSetAnimIfChanged(TObj *, int);
extern void playerSwimMove(TObj *);

/* Step 0x3E of the player: swims under water in eight directions. */
void playerStepSwimUnderwater(TObj *o)
{
    unsigned short d;
    switch (o->state) {
    case 0:
        playerSetAnim(o, 0x44, 0);
        o->timer = 10;
        ((PObj *)o)->bca = 1;
        PLAYER_EXT->animFrame = 0xff;
        o->state++;
    case 1:
        if (AnimAdvance(o) && (unsigned short)(*(unsigned short *)o->anim - 0x15b) >= 4)
            PlayerSetAnimIfChanged(o, 0x44);
        d = o->w76 & 7;
        switch (d) {
        case 0: o->w7a = 0; break;
        case 1: o->w7a = 0x20; break;
        case 2: o->w7a = 0x40; break;
        case 3: o->w7a = 0x60; break;
        case 4: o->w7a = 0x80; break;
        case 5: o->w7a = 0xa0; break;
        case 6: o->w7a = 0xc0; break;
        case 7: o->w7a = 0xe0; break;
        }
        if (o->w76 & 8)
            o->w74 = 0;
        else
            o->w74 = 0x200;
        if ((d = (o->w7a - o->wb6) & 0xff)) {
            if (d < 0x80)
                o->wb6 = o->wb6 + 4;
            else
                o->wb6 = o->wb6 - 4;
        }
        o->wb6 = (unsigned char)o->wb6;
        if (((o->wb6 - 0x40) & 0xff) < 0x80) {
            o->animFrame = 1;
            o->d8c = (o->wb6 + 0x80) & 0xff;
        } else {
            o->animFrame = 0;
            o->d8c = o->wb6;
        }
        if ((short)(o->w74 - o->wb2) > 0)
            o->wb2 += 8;
        else
            o->wb2 -= 8;
        if (SPAD.s1fc & SPAD.s3c4) {
            if ((unsigned short)(*(unsigned short *)o->anim - 0x15b) < 4) {
                PlayerSetAnimIfChanged(o, 0x45);
                o->wb2 = 0x400;
            }
        }
        playerSwimMove(o);
        if (SPAD.s1fc & SPAD.s3c6) {
            ((PObj *)o)->bca = 0;
            o->step = 0x44;
            o->state = 0;
        }
        if (o->y.p.whole < o->w56 + 8) {
            o->step = 0x3d;
            o->state = 0;
        }
        break;
    }
}
#endif
