// FUNC 801271d8 404 X010
// MATCHING 801271d8 404
#include "spad.h"
#include "player.h"
#include "TOBJ.H"

extern short NEG_SIN_TABLE[];
extern Fix16 *PLAYER_H[];
#define D_800A6078 PLAYER_H[0]
extern void playSFX(int);

/* Moves the player up and down in the water during the swimming lesson. */
void swimTeacherFloatPlayer(TObj *o, int n)
{
    int s;

    if (n >= 2) {
        o->ba7 += 2;
        s = NEG_SIN_TABLE[o->ba7] << 6;
        PLAYER.obj.y.raw = o->d34 + s;
        if (n == 3) {
            D_800A6078->raw += 0x8000;
            if (o->d30 + 0x40 < D_800A6078->p.whole) D_800A6078->p.whole = o->d30 + 0x40;
        } else if (n == 4) {
            D_800A6078->raw += -0x10000;
            if (D_800A6078->p.whole < o->d30 - 0x20) D_800A6078->p.whole = o->d30 - 0x20;
        } else {
            if (D_800A6078->p.whole != o->d30) {
                if (o->d30 < D_800A6078->p.whole) D_800A6078->raw -= 0x8000;
                else D_800A6078->raw += 0x8000;
            }
        }
    } else {
        o->ba7 += 8;
        s = NEG_SIN_TABLE[o->ba7] << 7;
        PLAYER.obj.y.raw = o->d34 + s;
        if (n && !(SPAD.s1f8 & 0x1f)) playSFX(0xe);
    }
}
