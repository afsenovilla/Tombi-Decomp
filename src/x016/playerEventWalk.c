// FUNC 8010df84 400 X016
// MATCHING 8010df84 400
typedef struct { char p0[5]; unsigned char step, state; char p1[0x24 - 7]; int anim; char p2[4]; unsigned int fl; } H;
typedef struct { char p0[0x2e]; unsigned short af; } P;
typedef struct { char p0[8]; unsigned char b8; } Q;
typedef struct {
    char p0[5]; unsigned char step, state; char p1[0x24 - 7]; int anim; char p2[4]; union { unsigned int fl; struct { unsigned short t, af; } s; } u;
    char p3[0x8c - 0x30]; int d8c; char p4[0xa0 - 0x90]; unsigned char da0, pa1, da2, da3; char p5[0xac - 0xa4]; unsigned char wac;
} O;
extern P *PLAYER_EXT;
extern Q *DAT_8009c330q;
extern unsigned short TICK_COUNT;
extern char A0de0[], A0e2c[];
extern void FUN_8001fec0(O *), playerSetAngleFromSlope(O *), playerSelectGroundAnim(O *), playerMoveByAngleSpeed(O *), playerStickToGround(O *), FUN_8001e4f0(int);

/* Event step of the player: walks along the ground with footstep sounds. */
void playerEventWalk(O *o)
{
    o->wac = 0;
    if (o->u.s.af < 2) {
        switch (o->state) {
        case 0:
            o->d8c = 0;
            ((Q *)PLAYER_EXT)->b8 = 0;
            o->state = o->state + 1;
        case 1:
            break;
        default:
            return;
        }
        FUN_8001fec0(o);
        playerSetAngleFromSlope(o);
        playerSelectGroundAnim(o);
        playerMoveByAngleSpeed(o);
        playerStickToGround(o);
        if ((TICK_COUNT & 7) == 0) {
            if ((TICK_COUNT & 0xf) == 0)
                FUN_8001e4f0(0);
            else
                FUN_8001e4f0(1);
        }
    } else {
        if ((o->u.fl & 0xa0000) == 0xa0000 && (o->da0 & 2)) {
            PLAYER_EXT->af = 0xffff;
            o->anim = (int)A0de0;
            o->da2 = 1;
        } else if ((o->u.fl & 0xc0000) == 0xc0000 && (o->da0 & 1)) {
            PLAYER_EXT->af = 0xffff;
            o->anim = (int)A0e2c;
            o->da3 = 1;
        } else {
            playerSelectGroundAnim(o);
        }
        o->step = 0;
        o->state = 0;
    }
}
