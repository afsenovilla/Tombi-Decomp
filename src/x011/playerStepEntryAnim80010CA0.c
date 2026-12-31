// FUNC 800f8660 136 X011
// MATCHING 800f8660 136
#include "TOBJ.H"
extern unsigned char SLOPE_TILT_TABLE[];
extern void func_8001e5f4(int a, int b); /* SfxPlay3 */
extern void func_8001fe94(TObj *o, int n); /* AnimJump */
extern char PLAYER_VERTICAL_JUMP_ANIM[];

/* Start of a player step with a fixed animation, drawn in front. No caller found. */
void playerStepEntryAnim80010CA0(TObj *o)
{
    unsigned char b;
    if (o->step != 0x49) {
        *((char *)&o->da0 + 2) = 1;
    }
    *(char *)&o->wac = 0;
    func_8001e5f4(0x1c, 0x7f);
    *(signed char *)&o->b0f = -8;
    o->anim = PLAYER_VERTICAL_JUMP_ANIM;
    func_8001fe94(o, 4);
    b = SLOPE_TILT_TABLE[o->wb0];
    o->state = o->state + 1;
    o->d8c = b;
}
