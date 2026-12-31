// FUNC 80118b30 80 X017
// MATCHING 80118b30 80
#include "gcd.h"
#include "player.h"
typedef struct { short s0, s2; } S2;
typedef struct { char p[0x1e]; unsigned char b1e; } PLY;
extern PLY *PLAYER_EXT;

/* Clears a flag of the player while they are at a part of the entrance, before the event. The flag's
 * meaning is not certain. */
void a17ClearPlayerExtB1e(void)
{
    if ((unsigned short)((*(S2 **)&PLAYER.obj.h)->s2 - 0x100) < 0x90 && GCD.bcfd6 == 0) PLAYER_EXT->b1e = 0;
}
