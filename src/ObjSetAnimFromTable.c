// FUNC 800efc04 136 X000
// MATCHING 800efc04 136
// VERSION SLPM_80165 x00 800EDA04 120
// VERSION SLPS_01144 x00 800EFD70 136
// VERSION BETA_980203 x00 800F472C 136
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x000 800EFC04 (ObjSetAnimFromTable.c):  56 player animations (PAL 90).
typedef struct O { char p[0x24]; int anim; } O;
typedef struct P { char p[0x2c]; unsigned short f; } P;
extern P *PLAYER_EXT;
typedef struct { int a[56]; } AnimTable;
extern AnimTable PLAYER_ANIM_TABLE; /* shared with FUN_800fe13c (one table in the retail .rodata) */

/* Points the player at the animation script of the current animation number. */
void ObjSetAnimFromTable(O *o)
{
    AnimTable t = PLAYER_ANIM_TABLE;
    o->anim = t.a[PLAYER_EXT->f];
}
#elif defined(VERSION_SLPS_01144)
typedef struct O { char p[0x24]; int anim; } O;
typedef struct P { char p[0x2c]; unsigned short f; } P;
extern P *PLAYER_EXT;
typedef struct { int a[74]; } AnimTable;
extern AnimTable PLAYER_ANIM_TABLE; /* shared with playerStepHazardRespawn (one table in the retail .rodata) */

/* Points the player at the animation script of the current animation number. */
void ObjSetAnimFromTable(O *o)
{
    AnimTable t = PLAYER_ANIM_TABLE;
    o->anim = t.a[PLAYER_EXT->f];
}
#elif defined(VERSION_BETA_980203)
// Beta version of PAL x000 800EFC04 (ObjSetAnimFromTable.c): SLPS_01144 branch of src/ObjSetAnimFromTable.c (0.941 masked) [-O2 -G0] (tools/demo_sweep.py)
typedef struct O { char p[0x24]; int anim; } O;
typedef struct P { char p[0x2c]; unsigned short f; } P;
extern P *PLAYER_EXT;
typedef struct { int a[74]; } AnimTable;
extern AnimTable PLAYER_ANIM_TABLE; /* shared with playerStepHazardRespawn (one table in the retail .rodata) */

/* Points the player at the animation script of the current animation number. */
void ObjSetAnimFromTable(O *o)
{
    AnimTable t = PLAYER_ANIM_TABLE;
    o->anim = t.a[PLAYER_EXT->f];
}
#else
typedef struct O { char p[0x24]; int anim; } O;
typedef struct P { char p[0x2c]; unsigned short f; } P;
extern P *PLAYER_EXT;
typedef struct { int a[90]; } AnimTable;
extern AnimTable PLAYER_ANIM_TABLE; /* shared with playerStepHazardRespawn (one table in the retail .rodata) */

/* Points the player at the animation script of the current animation number. */
void ObjSetAnimFromTable(O *o)
{
    AnimTable t = PLAYER_ANIM_TABLE;
    o->anim = t.a[PLAYER_EXT->f];
}
#endif
