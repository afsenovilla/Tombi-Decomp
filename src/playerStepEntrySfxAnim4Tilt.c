// FUNC 800f7a38 116 X000
// MATCHING 800f7a38 116
// probably: player step entry: sfx (0x1c,0x7f), PLAYER_HURT_ANIM sub 4, +0x8c = D_801152E8[slope], state++; unreferenced
#include "raw7.h"
extern void f1(int, int);
extern void f2(void *, int);
extern unsigned char SLOPE_TILT_TABLE[];
extern char PLAYER_HURT_ANIM[];

/* Start of a player step with a landing in the hurt animation, tilted by the slope. No caller found. */
void playerStepEntrySfxAnim4Tilt(char *o)
{
    f1(0x1c, 0x7f);
    U8(o, 0x9c) = 0;
    U8(o, 0xaa) = 0;
    PTR(o, 0x24) = PLAYER_HURT_ANIM;
    f2(o, 4);
    S32(o, 0x88) = 0;
    S32(o, 0x8c) = SLOPE_TILT_TABLE[S16(o, 0xb0)];
    U8(o, 6)++;
}
