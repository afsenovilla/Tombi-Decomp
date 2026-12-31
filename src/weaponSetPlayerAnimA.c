// FUNC 800314a8 224 MAIN0
// MATCHING 800314a8 224
extern char DAT_80010f50[], DAT_80010e80[], DAT_80010ea0[], DAT_80010ec0[];
static char DAT_80010f10[32] = {
    -0x66, 0, 0, 0, 0, 0, 6, 0, -0x65, 0, 0, 0, 0, 0, 6, 0,
    -0x64, 0, 0, 0, 0, 0, 6, 0, -0x65, 0, 0, 0, 0, 0, 6, -0x80,
};
static char DAT_80010f30[32] = {
    -0x63, 0, 0, 0, 0, 0, 6, 0, -0x62, 0, 0, 0, 0, 0, 6, 0,
    -0x61, 0, 0, 0, 0, 0, 6, 0, -0x62, 0, 0, 0, 0, 0, 6, -0x80,
};
extern char *PLAYER_ANIM;

/* Chooses the player's throwing animation by weapon step and direction, first set. */
void weaponSetPlayerAnimA(char *o)
{
    int s = (unsigned char)o[5];
    if (s != 1) {
        if (s < 2) {
            if (s == 0) {
        switch (*(unsigned short *)(o + 0x2e)) {
        case 0: case 1: case 2: case 3:
            PLAYER_ANIM = DAT_80010e80;
            break;
        case 4: case 5:
            PLAYER_ANIM = DAT_80010ea0;
            break;
        case 6: case 7:
            PLAYER_ANIM = DAT_80010ec0;
        }
            }
        }
    } else {
        switch (*(unsigned short *)(o + 0x2e)) {
        case 0: case 1: case 2: case 3:
            PLAYER_ANIM = DAT_80010f10;
            break;
        case 4: case 5:
            PLAYER_ANIM = DAT_80010f30;
            break;
        case 6: case 7:
            PLAYER_ANIM = DAT_80010f50;
        }
    }
}
