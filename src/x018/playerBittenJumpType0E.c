// FUNC 801064d0 500 X018
// MATCHING 801064d0 500
extern void SfxPlay2(int, int), ObjMotionStep(unsigned char *), AnimAdvance(unsigned char *), playerSetFallLean(unsigned char *), TileCollideAt(unsigned char *, int, int);
extern int ObjCheckHeadCollision(unsigned char *);
extern unsigned char *BITTEN_OBJECT;
extern short GVARS_PLAYER_DRIFT_H, GVARS_PLAYER_DRIFT_Y;
extern int GAME_AREA00_EVENT_CONTROL;
extern unsigned short PAD_PRESSED;

/* The player jumps with a bitten object of kinds 0xE or 0x29. */
void playerBittenJumpType0E(unsigned char *o)
{
    unsigned char *q;
    switch (o[7]) {
    case 0:
        q = BITTEN_OBJECT;
        *(short *)(o + 0x7c) = 0;
        if (q[2] == 0x29)
            q[5] = 3;
        else {
            q[5] = 1;
            o[0xac] = 0;
        }
        SfxPlay2(0x22, 0x23);
        o[7] = o[7] + 1;
    case 1:
        **(int **)(o + 0x40) += GVARS_PLAYER_DRIFT_H << 8;
        *(int *)(o + 0x14) += GVARS_PLAYER_DRIFT_Y << 8;
        ObjMotionStep(o);
        AnimAdvance(o);
        if (*(short *)(o + 0x7e) > 0) {
            *(int *)(o + 0x84) = 0;
            o[0x9c] = 2;
            *(short *)(o + 0x7e) = 0;
            o[0xac] = 1;
            if ((GAME_AREA00_EVENT_CONTROL & 0x40) != 0 && (*(volatile unsigned short *)&PAD_PRESSED & *(unsigned short *)0x1f8003c4) != 0)
                o[0xa7] = 1;
            playerSetFallLean(o);
            o[5] = 2;
            o[6] = 3;
            o[7] = 0;
        }
        TileCollideAt(o, (*(short **)(o + 0x40))[1], (short)(*(unsigned short *)(o + 0x16) + 0x10));
        if (ObjCheckHeadCollision(o) != 0) {
            *(int *)(o + 0x84) = 0;
            o[0x9c] = 2;
            o[0xac] = 1;
            *(short *)(o + 0x7e) = 0;
            if ((GAME_AREA00_EVENT_CONTROL & 0x40) != 0 && (*(volatile unsigned short *)&PAD_PRESSED & *(unsigned short *)0x1f8003c4) != 0)
                o[0xa7] = 1;
            playerSetFallLean(o);
            o[5] = 2;
            o[6] = 3;
            o[7] = 0;
        }
    }
}
