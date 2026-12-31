// FUNC 800f802c 112 X019
// MATCHING 800f802c 112
typedef struct O { char p0[6]; char st; char p1[0x24 - 7]; int anim; char p2[0x88 - 0x28]; int a; int b; char p3[0x9c - 0x90]; char c; char p4[0xaa - 0x9d]; char d; char p5[0xb0 - 0xab]; short idx; } O;
extern unsigned char SLOPE_TILT_TABLE[];
extern char PLAYER_HURT_ANIM[];
extern void SfxPlay3(int, int);
extern void AnimJump(O *, int);

/* Start of a player step with a landing in the hurt animation. No caller found. */
void playerStepEntrySfxAnim1State5(O *o)
{
    SfxPlay3(0x1c, 0x7f);
    o->c = 0;
    o->d = 0;
    o->anim = (int)PLAYER_HURT_ANIM;
    AnimJump(o, 1);
    o->a = 0;
    {
        int v = SLOPE_TILT_TABLE[o->idx];
        o->st = 5;
        o->b = v;
    }
}
