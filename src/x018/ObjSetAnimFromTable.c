// FUNC 800efc04 136 X018
// MATCHING 800efc04 136
typedef struct O { char p[0x24]; int anim; } O;
typedef struct P { char p[0x2c]; unsigned short f; } P;
extern P *PLAYER_EXT;
typedef struct { int a[90]; } AnimTable;
extern AnimTable PLAYER_ANIM_TABLE; /* shared with playerStepHazardRespawn (one table in the retail .rodata) */

/* Sets the animation of the object from the table of player animations, by the current animation number. */
void ObjSetAnimFromTable(O *o)
{
    AnimTable t = PLAYER_ANIM_TABLE;
    o->anim = t.a[PLAYER_EXT->f];
}
