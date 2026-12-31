// FUNC 800fb0c0 448 X000
// MATCHING 800fb0c0 448
// VERSION SLPS_01144 x00 800FAD34 448
#if defined(VERSION_SLPS_01144)
// Japanese version of PAL x000 800FB0C0 (playerRopeAdjustLength.c): 64 -> 16384, 16 -> 4096.
typedef struct P { char pad0[0xa]; unsigned char b0a; char pad1[0x20 - 0xb]; unsigned short w20, w22; } P;
extern volatile unsigned short PAD_PRESSED[];
extern P *PLAYER_EXT;
extern int ObjCheckHeadCollision(char *);
#define I32(p, o) (*(int *)((p) + (o)))
#define S16(p, o) (*(short *)((p) + (o)))

/* Climbs up or down the rope with Up and Down. */
void playerRopeAdjustLength(char *o)
{
    P *q;
    int t;
#define pad PAD_PRESSED
    if (!(*pad & 0x1000))
        PLAYER_EXT->w20 = 0;
    if (!(*pad & 0x4000))
        PLAYER_EXT->w22 = 0;
    if (PLAYER_EXT->b0a == 0) {
        if ((*pad & 0x1000) && ObjCheckHeadCollision(o) == 0) {
            q = PLAYER_EXT;
            I32(o, 0x38) -= q->w20 << 8;
            if ((q->w20 += 8) > 0x200)
                q->w20 = 0x200;
            if (I32(o, 0x38) < 0x280000)
                I32(o, 0x38) = 0x280000;
        }
        if (*pad & 0x4000) {
            q = PLAYER_EXT;
            I32(o, 0x38) += q->w22 << 8;
            if ((q->w22 += 8) > 0x200)
                q->w22 = 0x200;
            if (I32(o, 0x38) > 0x780000)
                I32(o, 0x38) = 0x780000;
        }
    }
    t = S16(o, 0x3a);
    S16(o, 0xb4) = t;
    if (t < 0x28)
        S16(o, 0xb4) = 0x28;
    if (S16(o, 0xb4) > 0x78)
        S16(o, 0xb4) = 0x78;
}
#else
typedef struct P { char pad0[0xa]; unsigned char b0a; char pad1[0x20 - 0xb]; unsigned short w20, w22; } P;
extern volatile unsigned short PAD_PRESSED[];
extern P *PLAYER_EXT;
extern int ObjCheckHeadCollision(char *);
#define I32(p, o) (*(int *)((p) + (o)))
#define S16(p, o) (*(short *)((p) + (o)))

/* Climbs up or down the rope with Up and Down. */
void playerRopeAdjustLength(char *o)
{
    P *q;
    int t;
#define pad PAD_PRESSED
    if (!(*pad & 0x10))
        PLAYER_EXT->w20 = 0;
    if (!(*pad & 0x40))
        PLAYER_EXT->w22 = 0;
    if (PLAYER_EXT->b0a == 0) {
        if ((*pad & 0x10) && ObjCheckHeadCollision(o) == 0) {
            q = PLAYER_EXT;
            I32(o, 0x38) -= q->w20 << 8;
            if ((q->w20 += 8) > 0x200)
                q->w20 = 0x200;
            if (I32(o, 0x38) < 0x280000)
                I32(o, 0x38) = 0x280000;
        }
        if (*pad & 0x40) {
            q = PLAYER_EXT;
            I32(o, 0x38) += q->w22 << 8;
            if ((q->w22 += 8) > 0x200)
                q->w22 = 0x200;
            if (I32(o, 0x38) > 0x780000)
                I32(o, 0x38) = 0x780000;
        }
    }
    t = S16(o, 0x3a);
    S16(o, 0xb4) = t;
    if (t < 0x28)
        S16(o, 0xb4) = 0x28;
    if (S16(o, 0xb4) > 0x78)
        S16(o, 0xb4) = 0x78;
}
#endif
