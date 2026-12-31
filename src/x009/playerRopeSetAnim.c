// FUNC 800fb370 164 X009
// MATCHING 800fb370 164
typedef struct P { char pad[0x2c]; unsigned short w2c; unsigned short w2e; } P;
extern P *PLAYER_EXT;
extern void ObjSetAnimFromTable();
extern void AnimJump();

/* Chooses the animation frame of the player on the rope by the angle of the swing. */
void playerRopeSetAnim(char *o)
{
    if (*(short *)(o + 0xb4) > 0x28) {
        unsigned u = (*(int *)(o + 0x84) >> 3) & 0xf;
        PLAYER_EXT->w2c = 0x31;
        ObjSetAnimFromTable(o);
        AnimJump(o, u);
    } else {
        PLAYER_EXT->w2c = 0x31;
        ObjSetAnimFromTable(o);
        AnimJump(o, 0xf);
    }
    PLAYER_EXT->w2e = PLAYER_EXT->w2c;
}
