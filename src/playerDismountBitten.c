// FUNC 80105a34 176 X000
// MATCHING 80105a34 176
// probably: player dismount helper: clears the motion fields; bitten object type 0x1C goes to step 0x2A/0x2B by GV2.bb1 (bab |= 0x80), else step 0; unreferenced
// VERSION SLPM_80165 x00 800FEC08 160
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x000 80105A34 (playerDismountBitten.c): +0x8c reset to 0 (PAL per-object table value). keeps +0xac except for the two dismount cases (case 2 sets it to 2).
#include "gv2.h"
typedef struct {
    char p0[5];
    unsigned char step;   /* 05 */
    unsigned char state;  /* 06 */
    char p7[0x7e - 7];
    short w7e;            /* 7e */
    char p80[4];
    int d84;              /* 84 */
    char p88[4];
    int d8c;              /* 8c */
    char p90[0x9c - 0x90];
    unsigned char b9c;    /* 9c */
    char p9d[0xa7 - 0x9d];
    unsigned char ba7;    /* a7 */
    char pa8[0xab - 0xa8];
    unsigned char bab;    /* ab */
    unsigned char bac;    /* ac */
    char pad[0xb0 - 0xad];
    short wb0;            /* b0 */
    short wb2;            /* b2 */
} S;
typedef struct { char p[2]; unsigned char type; } T;
typedef struct { char p[8]; unsigned char b8; } U;
extern unsigned char SLOPE_TILT_TABLE[];
extern U *PLAYER_EXT;
extern T *BITTEN_OBJECT;

/* Makes the player let go of the bitten object and stand, or start one of the two reactions (steps 0x2A / 0x2B)
 * if it was the object made from a red flower and the blue powder (type 0x1C). */
void playerDismountBitten(S *o)
{
    o->d8c = 0;
    PLAYER_EXT->b8 = 0;
    o->b9c = 0;
    o->ba7 = 0;
    o->d84 = 0;
    o->wb2 = 0;
    o->w7e = 0;
    if (BITTEN_OBJECT->type == 0x1c) {
        switch (GV2.bb1) {
        case 1:
            o->bac = 0;
            o->step = 0x2a;
            o->state = 0;
            o->bab |= 0x80;
            return;
        case 2:
            o->bac = 2;
            o->step = 0x2b;
            o->state = 0;
            o->bab |= 0x80;
            return;
        }
        o->bac = 0;
    }
    o->step = 0;
    o->state = 0;
}
#else
#include "gv2.h"
typedef struct {
    char p0[5];
    unsigned char step;   /* 05 */
    unsigned char state;  /* 06 */
    char p7[0x7e - 7];
    short w7e;            /* 7e */
    char p80[4];
    int d84;              /* 84 */
    char p88[4];
    int d8c;              /* 8c */
    char p90[0x9c - 0x90];
    unsigned char b9c;    /* 9c */
    char p9d[0xa7 - 0x9d];
    unsigned char ba7;    /* a7 */
    char pa8[0xab - 0xa8];
    unsigned char bab;    /* ab */
    unsigned char bac;    /* ac */
    char pad[0xb0 - 0xad];
    short wb0;            /* b0 */
    short wb2;            /* b2 */
} S;
typedef struct { char p[2]; unsigned char type; } T;
typedef struct { char p[8]; unsigned char b8; } U;
extern unsigned char SLOPE_TILT_TABLE[];
extern U *PLAYER_EXT;
extern T *BITTEN_OBJECT;

/* Makes the player let go of the bitten object and stand, or start one of the two reactions (steps 0x2A / 0x2B)
 * if it was the object made from a red flower and the blue powder (type 0x1C). */
void playerDismountBitten(S *o)
{
    o->d8c = SLOPE_TILT_TABLE[o->wb0];
    PLAYER_EXT->b8 = 0;
    o->b9c = 0;
    o->ba7 = 0;
    o->bac = 0;
    o->d84 = 0;
    o->wb2 = 0;
    o->w7e = 0;
    if (BITTEN_OBJECT->type == 0x1c) {
        switch (GV2.bb1) {
        case 1:
            o->bac = 0;
            o->step = 0x2a;
            o->state = 0;
            o->bab |= 0x80;
            return;
        case 2:
            o->bac = 0;
            o->step = 0x2b;
            o->state = 0;
            o->bab |= 0x80;
            return;
        }
        o->bac = 0;
    }
    o->step = 0;
    o->state = 0;
}
#endif
