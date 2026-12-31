// FUNC 80035198 348 MAIN0
// MATCHING 80035198 348
extern int GetGraphType(void);
extern unsigned short GetClut(int, int);
extern short *WEAPON_STATE;
extern short WEAPON_BEND_PARAMS[];
extern unsigned short *PLAYER_H, *PLAYER_D;
extern unsigned short PLAYER_Y[];

/* Gets a value of the drawing page, by the kind of graphics chip. */
static __inline__ short getm(void)
{
    if (GetGraphType() == 1) return 0x80;
    if (GetGraphType() == 2) return 0x80;
    return 0x20;
}

/* Sets up weapon types 8 and 9 (grapples): palettes, bend and depth. */
void weapon8to9Init(unsigned char *o)
{
    short *p;
    WEAPON_STATE = (short *)(o + 0xac);
    if (o[6] == 0) {
        if (GetGraphType() != 1)
            GetGraphType();
        p = WEAPON_STATE;
        *(short *)(o + 0xb0) = 0;
        p[4] = getm();
        WEAPON_STATE[3] = GetClut(0x80, 0x1ef);
        WEAPON_STATE[5] = GetClut(0x80, 0x1f0);
        WEAPON_BEND_PARAMS[0] = 0xf;
        WEAPON_BEND_PARAMS[1] = 8;
        WEAPON_BEND_PARAMS[2] = 0x5a;
        *(signed char *)(o + 0xf) = -9;
        o[0xa] = 0;
        (*(unsigned short **)(o + 0x40))[1] = PLAYER_H[1];
        *(unsigned short *)(o + 0x16) = PLAYER_Y[0] - 0x10;
        (*(unsigned short **)(o + 0x44))[1] = PLAYER_D[1];
        *(short *)(o + 0x80) = 0;
        *(short *)(o + 0x82) = 0;
        *(short *)(o + 0x2e) = 0;
        o[1] = 1;
        o[6] = 0;
    }
}
