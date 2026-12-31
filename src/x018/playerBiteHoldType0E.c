// FUNC 80103d40 768 X018
// MATCHING 80103d40 768
typedef struct { short s0, s2; } H;
typedef struct O {
    char p0[5]; unsigned char b5, b6; char p1[0x12 - 7]; short x12; char p2[2]; short y16; char p3[2]; short z1a;
    char p4a[4]; short s20; char p4b[0x2e - 0x22]; unsigned short w2e; char p4[0x40 - 0x30]; H *h;
    char p5[0x69 - 0x44]; unsigned char b69; char p5b[0x70 - 0x6a]; short s70; char p6[0x7c - 0x72]; short vx, vy;
    char p7[0x8c - 0x80]; int a8c; char p7b[0x9c - 0x90]; unsigned char b9c; char p8[0xac - 0x9d]; unsigned char bac;
    char p9[0xb2 - 0xad]; unsigned short wb2;
} O;
extern O *BITTEN_OBJECT;
extern O *PLAYER_EXT;
extern unsigned short PAD_PRESSED;
extern unsigned short BUTTON_MASK_B, JOYPAD_STATE;
extern void playerAirAccelerateX(O *);
extern void FUN_8001fd94(O *); /* ObjAddVelY7E */
extern void FUN_800eeb5c(O *, int); /* PlayerSetAnimIfChanged */
extern void playerSetAnim(O *, int, int);
extern short FUN_8003fd78(O *, int, int); /* probeSidesAndApplyTileResponse */

/* The player holds a bitten object of kind 0xE. */
void playerBiteHoldType0E(O *o)
{
    short flag;
    O *p;
    volatile unsigned short *pad;
    switch (o->b6) {
    case 1:
        o->s20++;
        playerAirAccelerateX(o);
        *(int *)o->h += o->vx << 8;
        o->vy += 8;
        if (o->vy > 0x680) o->vy = 0x680;
        if (o->vy < -0x680) o->vy = -0x680;
        FUN_8001fd94(o);
        flag = 0;
        o->y16 += 8;
        if (o->y16 + BITTEN_OBJECT->s70 >= BITTEN_OBJECT->y16) {
            o->y16 = BITTEN_OBJECT->y16 - BITTEN_OBJECT->s70;
            flag = 1;
        }
        if (o->vx < 0) {
            o->h->s2 -= 8;
            if (o->h->s2 <= BITTEN_OBJECT->h->s2) {
                o->h->s2 = BITTEN_OBJECT->h->s2;
                if (flag) {
                    playerSetAnim(o, 0xd, 0);
                    PLAYER_EXT->w2e = 0xff;
                }
            }
        } else {
            o->h->s2 += 8;
            if (o->h->s2 >= BITTEN_OBJECT->h->s2) {
                o->h->s2 = BITTEN_OBJECT->h->s2;
                if (flag) {
                    playerSetAnim(o, 0xd, 0);
                    PLAYER_EXT->w2e = 0xff;
                }
            }
        }
        if (o->b69 != 0 || FUN_8003fd78(o, (short)(BITTEN_OBJECT->y16 - o->y16 - o->s70), 1) || o->s20 > 10) {
            o->s20 = 0;
            FUN_800eeb5c(o, 0xd);
            o->bac = 3;
            o->b9c = 0;
            o->vx = 0;
            o->vy = 0;
            p = BITTEN_OBJECT;
            o->h->s2 = p->h->s2;
            o->y16 = p->y16 - p->s70;
            o->a8c = ((unsigned char *)p)[0x8c];
            o->b6 = 2;
        }
        break;
    case 2:
        pad = &PAD_PRESSED;
        if (*pad & 0x80) o->w2e = 1;
        if (*pad & 0x20) o->w2e = 0;
        p = BITTEN_OBJECT;
        o->h->s2 = p->h->s2;
        o->y16 = p->y16 - p->s70;
        if (JOYPAD_STATE & BUTTON_MASK_B) {
            o->b9c = 1;
            o->b69 = 0;
            o->wb2 = 0;
            o->b5 = 0xf;
            o->b6 = 0;
        }
        break;
    }
}
