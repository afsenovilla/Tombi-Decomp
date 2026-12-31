// FUNC 800f809c 148 X000
// MATCHING 800f809c 148
// probably: player step entry: anim sub 1, y shifted +-12 by facing, slope tilt table; unreferenced
// VERSION SLPM_80165 x00 800F49D0 132
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x000 800F809C (playerStepEntryAnim1ShiftY.c): +0x8c reset to 0 (PAL table value).
extern void FUN_8001e5f4(int, int);
extern void FUN_8001fe94(void *, int);
extern char DAT_801152e8[];
extern char PLAYER_HURT_ANIM[];

/* Start of a player step with a small vertical shift. No caller found. */
void playerStepEntryAnim1ShiftY(char *o)
{
    unsigned char b;
    short *h;
    short d; int c; int p;
    FUN_8001e5f4(0x1c, 0x7f);
    o[0x9c] = 0;
    o[0xaa] = 0;
    *(char **)(o + 0x24) = PLAYER_HURT_ANIM;
    FUN_8001fe94(o, 1);
    c = *(unsigned short *)(o + 0x2e) & 1;
    h = *(short **)(o + 0x40);
    p = h[1];
    if (c) d = p - 12; else d = p + 12;
    h[1] = d;
    *(int *)(o + 0x88) = 0;
    *(unsigned int *)(o + 0x8c) = 0;
    o[6]++;
}
#else
extern void FUN_8001e5f4(int, int);
extern void FUN_8001fe94(void *, int);
static char DAT_801152e8[36] = {
    0, 0, 0, -2, -4, -6, -8, -0xc, -0x10, -0x14, -0x18, -0x1c, -0x20, -0x24, -0x28, -0x2c,
    -0x30, 0, 0, 0, 0x60, 0x58, 0x50, 0x48, 0x40, 0x38, 0x30, 0x28, 0x20, 0x18, 0x10, 0xc,
    8, 4,
};
extern char PLAYER_HURT_ANIM[];

/* Start of a player step with a small vertical shift. No caller found. */
void playerStepEntryAnim1ShiftY(char *o)
{
    unsigned char b;
    short *h;
    short d; int c; int p;
    FUN_8001e5f4(0x1c, 0x7f);
    o[0x9c] = 0;
    o[0xaa] = 0;
    *(char **)(o + 0x24) = PLAYER_HURT_ANIM;
    FUN_8001fe94(o, 1);
    c = *(unsigned short *)(o + 0x2e) & 1;
    h = *(short **)(o + 0x40);
    p = h[1];
    if (c) d = p - 12; else d = p + 12;
    h[1] = d;
    *(int *)(o + 0x88) = 0;
    b = DAT_801152e8[*(short *)(o + 0xb0)];
    o[6]++;
    *(unsigned int *)(o + 0x8c) = b;
}
#endif
