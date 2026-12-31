// FUNC 800f8660 136 X002
// MATCHING 800f8660 136
#include "TOBJ.H"
extern unsigned char SLOPE_TILT_TABLE[];
extern void SfxPlay3(int a, int b);
extern void AnimJump(TObj *o, int n);
extern char PLAYER_VERTICAL_JUMP_ANIM[];

/* Start of a player step with a fixed animation, drawn in front. No caller found. */
void playerStepEntryAnim80010CA0(TObj *o)
{
    unsigned char b;
    if (o->step != 0x49) {
        *((char *)&o->da0 + 2) = 1;
    }
    *(char *)&o->wac = 0;
    SfxPlay3(0x1c, 0x7f);
    *(signed char *)&o->b0f = -8;
    o->anim = PLAYER_VERTICAL_JUMP_ANIM;
    AnimJump(o, 4);
    b = SLOPE_TILT_TABLE[o->wb0];
    o->state = o->state + 1;
    o->d8c = b;
}
