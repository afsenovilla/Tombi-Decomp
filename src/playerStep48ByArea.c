// FUNC 80106a18 312 X000
// MATCHING 80106a18 312
// VERSION SLPS_01144 x00 80106754 240
// VERSION BETA_980203 x00 8010A99C 312
#if defined(VERSION_SLPS_01144)
typedef struct {
    char p0[5]; unsigned char a5, a6, a7; char p1[0x20 - 8]; short s20; char p2[0x2e - 0x22]; unsigned short af;
    char p3[0x69 - 0x30]; unsigned char b69; char p4[0x8c - 0x6a]; int d8c; char p5[0x9c - 0x90]; unsigned char b9c, b9d;
    char p6[0xac - 0x9e]; unsigned char bac; char p7[3]; short wb0, wb2; char p8[2]; short wb6; char p9[0xc6 - 0xb8];
    unsigned char bc6, bc7; char pa[0xe3 - 0xc8]; unsigned char be3;
} O;
typedef struct { unsigned char z; char p[0x1f]; short s20; } P;
typedef struct { char p[2]; unsigned char k; } K;
extern P *PLAYER_EXT;
extern K *BITTEN_OBJECT;
extern void PlayerSetAnimIfChanged(O *, int);
extern void playerReleaseBittenAndClearFlags(O *);
extern void FUN_8011c758(O *);
extern void FUN_8011d5f4(O *);
extern void FUN_8011b47c(O *);

/* Step 0x48 of the player: prepares them and runs the function of the current area. */
void func_80106754(O *o)
{
    if (o->a6 == 0) {
        PLAYER_EXT->s20 = 0;
        o->bc7 = 1;
        o->b9d = 0;
        o->bc6 = 0;
        *((unsigned char *)o + 0xd3) = 0;
        o->s20 = 0;
        o->wb2 = 0;
        o->wb6 = 0;
        o->wb0 = 0;
        o->d8c = 0;
        o->af = o->af & 1;
        PLAYER_EXT->z = 0;
        PlayerSetAnimIfChanged(o, 13);
        o->a7 = 0;
        o->a6 = o->a6 + 1;
    } else {
        switch (BITTEN_OBJECT->k) {
        case 0xe:
            FUN_8011c758(o);
            break;
        case 0x27:
            FUN_8011d5f4(o);
            break;
        default:
            FUN_8011b47c(o);
            break;
        }
    }
}
#elif defined(VERSION_BETA_980203)
// Beta version of PAL x000 80106A18 (playerStep48ByArea.c): PAL C of src/playerStep48ByArea.c, edited (tools/jp_autofix.py edits) [-O2 -G0] (tools/demo_sweep.py)
typedef struct {
    char p0[5]; unsigned char a5, a6, a7; char p1[0x20 - 8]; short s20; char p2[0x2e - 0x22]; unsigned short af;
    char p3[0x69 - 0x30]; unsigned char b69; char p4[0x8c - 0x6a]; int d8c; char p5[0x9c - 0x90]; unsigned char b9c, b9d;
    char p6[0xac - 0x9e]; unsigned char bac; char p7[3]; short wb0, wb2; char p8[2]; short wb6; char p9[0xc6 - 0xb8];
    unsigned char bc6, bc7; char pa[0xd7 - 0xc8]; unsigned char be3;
} O;
typedef struct { unsigned char z; char p[0x1f]; short s20; } P;
typedef struct { char p[2]; unsigned char k; } K;
extern P *PLAYER_EXT;
extern K *BITTEN_OBJECT;
extern void PlayerSetAnimIfChanged(O *, int);
extern void playerReleaseBittenAndClearFlags(O *);
extern void FUN_8011c758(O *);
extern void FUN_8011d5f4(O *);
extern void FUN_8011b47c(O *);

/* Step 0x48 of the player: prepares them and runs the function of the current area. */
void playerStep48ByArea(O *o)
{
    if (o->a6 == 0) {
        PLAYER_EXT->s20 = 0;
        o->bc7 = 1;
        o->b9d = 0;
        o->bc6 = 0;
        o->be3 = 0;
        o->s20 = 0;
        o->wb2 = 0;
        o->wb6 = 0;
        o->wb0 = 0;
        o->d8c = 0;
        o->af = o->af & 1;
        PLAYER_EXT->z = 0;
        PlayerSetAnimIfChanged(o, 13);
        o->a7 = 0;
        o->a6 = o->a6 + 1;
    } else {
        switch (BITTEN_OBJECT->k) {
        case 0xe:
            FUN_8011c758(o);
            break;
        case 0x27:
            FUN_8011d5f4(o);
            break;
        case 0x3d:
            FUN_8011b47c(o);
            break;
        default:
            playerReleaseBittenAndClearFlags(o);
            o->b9c = 0;
            o->b69 = 0;
            o->bac = 0;
            o->wb2 = 0;
            o->a5 = 0x3e;
            o->a6 = 0;
            break;
        }
    }
}
#else
typedef struct {
    char p0[5]; unsigned char a5, a6, a7; char p1[0x20 - 8]; short s20; char p2[0x2e - 0x22]; unsigned short af;
    char p3[0x69 - 0x30]; unsigned char b69; char p4[0x8c - 0x6a]; int d8c; char p5[0x9c - 0x90]; unsigned char b9c, b9d;
    char p6[0xac - 0x9e]; unsigned char bac; char p7[3]; short wb0, wb2; char p8[2]; short wb6; char p9[0xc6 - 0xb8];
    unsigned char bc6, bc7; char pa[0xe3 - 0xc8]; unsigned char be3;
} O;
typedef struct { unsigned char z; char p[0x1f]; short s20; } P;
typedef struct { char p[2]; unsigned char k; } K;
extern P *PLAYER_EXT;
extern K *BITTEN_OBJECT;
extern void PlayerSetAnimIfChanged(O *, int);
extern void playerReleaseBittenAndClearFlags(O *);
extern void FUN_8011c758(O *);
extern void FUN_8011d5f4(O *);
extern void FUN_8011b47c(O *);

/* Step 0x48 of the player: prepares them and runs the function of the current area. */
void playerStep48ByArea(O *o)
{
    if (o->a6 == 0) {
        PLAYER_EXT->s20 = 0;
        o->bc7 = 1;
        o->b9d = 0;
        o->bc6 = 0;
        o->be3 = 0;
        o->s20 = 0;
        o->wb2 = 0;
        o->wb6 = 0;
        o->wb0 = 0;
        o->d8c = 0;
        o->af = o->af & 1;
        PLAYER_EXT->z = 0;
        PlayerSetAnimIfChanged(o, 13);
        o->a7 = 0;
        o->a6 = o->a6 + 1;
    } else {
        switch (BITTEN_OBJECT->k) {
        case 0xe:
            FUN_8011c758(o);
            break;
        case 0x27:
            FUN_8011d5f4(o);
            break;
        case 0x3d:
            FUN_8011b47c(o);
            break;
        default:
            playerReleaseBittenAndClearFlags(o);
            o->b9c = 0;
            o->b69 = 0;
            o->bac = 0;
            o->wb2 = 0;
            o->a5 = 0x3e;
            o->a6 = 0;
            break;
        }
    }
}
#endif
