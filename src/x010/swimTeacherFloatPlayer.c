// FUNC 801271d8 404 X010
// MATCHING 801271d8 404
#include "spad.h"
#include "player.h"
#include "TOBJ.H"

extern short NEG_SIN_TABLE[];
extern Fix16 *PLAYER_H[];
#define PLAYER_H PLAYER_H[0]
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
            PLAYER_H->raw += 0x8000;
            if (o->d30 + 0x40 < PLAYER_H->p.whole) PLAYER_H->p.whole = o->d30 + 0x40;
        } else if (n == 4) {
            PLAYER_H->raw += -0x10000;
            if (PLAYER_H->p.whole < o->d30 - 0x20) PLAYER_H->p.whole = o->d30 - 0x20;
        } else {
            if (PLAYER_H->p.whole != o->d30) {
                if (o->d30 < PLAYER_H->p.whole) PLAYER_H->raw -= 0x8000;
                else PLAYER_H->raw += 0x8000;
            }
        }
    } else {
        o->ba7 += 8;
        s = NEG_SIN_TABLE[o->ba7] << 7;
        PLAYER.obj.y.raw = o->d34 + s;
        if (n && !(SPAD.s1f8 & 0x1f)) playSFX(0xe);
    }
}
