// FUNC 80130a38 376 X000
// MATCHING 80130a38 376
extern int DAT_8013ad4c;
extern unsigned short RED_BIRD_RAND_STATE_TABLE[];
typedef struct G { char p0[0x16]; unsigned short y; char p2[0x40 - 0x18]; char *h; char *d; } G;
extern G PLAYER;
extern void AnimLoadDuration(void *);
extern void playSFX(int);
extern unsigned Rand(void);
extern void AnimAdvance(void *);

/* Red bird: flaps in place with its cry. */
void redBirdStep2(unsigned char *o)
{
    unsigned short a;
    switch (o[7]) {
    case 0:
        *(short *)(o + 0x20) = 0x8a;
        *(short *)(o + 0x22) = 1;
        *(short *)(o + 0xb4) = 0;
        o[7] = o[7] + 1;
    case 1:
        *(short *)(o + 0x22) = *(short *)(o + 0x22) - 1;
        if (*(short *)(o + 0x22) == 0) {
            *(short *)(o + 0xac) = 7;
            *(int *)(o + 0x24) = DAT_8013ad4c;
            AnimLoadDuration(o);
            if (*(unsigned short *)(o + 0xca) != 0)
                playSFX(0x13);
            *(short *)(o + 0x22) = 0x2e;
        }
        *(short *)(o + 0x20) = *(short *)(o + 0x20) - 1;
        if (*(short *)(o + 0x20) == 0) {
            o[6] = RED_BIRD_RAND_STATE_TABLE[Rand() & 0xf];
            o[7] = 0;
            if (*(short *)(*(char **)(o + 0x44) + 2) == *(short *)(PLAYER.d + 2)) {
                a = PLAYER.y - *(unsigned short *)(o + 0x16) + 0x30;
                if ((unsigned short)(*(unsigned short *)(PLAYER.h + 2) - *(unsigned short *)(*(char **)(o + 0x40) + 2) + 0x80) < 0x100 && a < 0xf8) {
                    o[6] = 4;
                    o[7] = 0;
                }
            }
        }
        break;
    }
    AnimAdvance(o);
}
