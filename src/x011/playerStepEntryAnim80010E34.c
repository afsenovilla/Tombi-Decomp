// FUNC 80108f60 128 X011
// MATCHING 80108f60 128
#include "raw7.h"
extern unsigned char SLOPE_TILT_TABLE[];
extern char PLAYER_LANE_JUMP_ANIM[];
extern void SfxPlay3(int, int);
extern void AnimJump(char *, int);

/* Start of a player step with a sound and a fixed animation. No caller found. */
void playerStepEntryAnim80010E34(char *o)
{
    int t;
    SfxPlay3(0x1c, 0x7f);
    U8(o, 0xa3) = 1;
    PTR(o, 0x24) = PLAYER_LANE_JUMP_ANIM;
    AnimJump(o, 2);
    S16(*(char **)(o + 0x44), 2) = U16(o, 0xf6);
    t = SLOPE_TILT_TABLE[S16(o, 0xb0)];
    U8(o, 0xac) = 0;
    U8(o, 6) = 3;
    S32(o, 0x8c) = t;
}
