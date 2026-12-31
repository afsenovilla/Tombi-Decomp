// FUNC 800eea7c 104 X019
// MATCHING 800eea7c 104
typedef struct D { char pad[0x2c]; unsigned short a; unsigned short b; } D;
extern D *PLAYER_EXT;
extern void ObjSetAnimFromTable(int);
extern void AnimJump(int, int);

/* Sets an animation of the player at a frame, even if it was already playing. */
void playerSetAnim(int o, short a, short c)
{
    PLAYER_EXT->a = a;
    ObjSetAnimFromTable(o);
    AnimJump(o, c);
    PLAYER_EXT->b = PLAYER_EXT->a;
}
