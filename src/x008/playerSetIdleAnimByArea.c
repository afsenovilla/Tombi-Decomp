// FUNC 800eebc4 124 X008
// MATCHING 800eebc4 124
typedef struct S { char pad[0x24]; void *anim; char pad2[0x8c - 0x28]; int v; } S;
extern unsigned short GAME;
extern short GVARS_PLAYER_DRIFT_H;
extern char DAT_800112e0[];
extern char PLAYER_FALL_ANIM[];
extern void AnimLoadDuration(S *s);
extern void AnimJump(S *s, int n);

/* Sets the falling animation of the player, with another one for the wind of area 3. */
void playerSetIdleAnimByArea(S *s)
{
    if (GAME == 3 && GVARS_PLAYER_DRIFT_H != 0) {
        s->anim = DAT_800112e0;
        AnimLoadDuration(s);
    } else {
        s->anim = PLAYER_FALL_ANIM;
        AnimJump(s, 3);
    }
    s->v = 0;
}
