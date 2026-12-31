// DATA 800e8404 360 X000
// Data of X000 that no C function defines (yet): one array per address something points to; animation scripts
// with the macros of include/tomba/anim.h, pointers as symbols, strings as strings, the rest as words.
#include "anim.h"

extern char D_80010748[]; /* PLAYER_IDLE_ANIM */
extern char D_8001079C[];
extern char D_800107A4[];
extern char D_800107D4[];
extern char D_80010814[]; /* PLAYER_WALK_ANIM */
extern char D_80010888[]; /* PLAYER_JOG_ANIM */
extern char D_8001090C[]; /* PLAYER_RUN_ANIM */
extern char D_80010990[];
extern char D_800109A0[];
extern char D_80010A04[];
extern char D_80010A2C[];
extern char D_80010A54[];
extern char D_80010A9C[];
extern char D_80010AD0[];
extern char D_80010AE8[]; /* PLAYER_FALL_ANIM */
extern char D_80010B10[];
extern char D_80010B20[];
extern char D_80010B78[];
extern char D_80010B80[];
extern char D_80010BE0[];
extern char D_80010BE8[];
extern char D_80010C0C[]; /* PLAYER_CLIMB_BACK_ANIM */
extern char D_80010C50[]; /* PLAYER_HURT_ANIM */
extern char D_80010CA0[]; /* PLAYER_VERTICAL_JUMP_ANIM */
extern char D_80010CE0[];
extern char D_80010CE8[];
extern char D_80010D1C[];
extern char D_80010D50[];
extern char D_80010D68[]; /* PLAYER_CROUCH_ANIM */
extern char D_80010DE0[];
extern char D_80010DE8[];
extern char D_80010DF0[];
extern char D_80010DF8[];
extern char D_80010E2C[];
extern char D_80010E34[]; /* PLAYER_LANE_JUMP_ANIM */
extern char D_80010E5C[];
extern char D_80010FA0[];
extern char D_80011020[];
extern char D_80011038[];
extern char D_80011048[];
extern char D_8001106C[];
extern char D_80011084[];
extern char D_80011098[];
extern char D_800110E4[];
extern char D_800110F0[];
extern char D_80011130[];
extern char D_80011148[]; /* PLAYER_CLIMB_OBJECT_ANIM */
extern char D_8001117C[];
extern char D_800111A0[];
extern char D_800111C0[];
extern char D_800111E0[]; /* PLAYER_CROUCH_WALK_ANIM */
extern char D_80011224[];
extern char D_80011258[];
extern char D_8001129C[];
extern char D_800112E0[];
extern char D_80011304[];
extern char D_800113DC[];
extern char D_80011408[];
extern char D_80011418[];
extern char D_80011428[];
extern char D_80011430[];
extern char D_80011440[];
extern char D_80011460[];
extern char D_80011470[];
extern char D_800114B8[];
extern char D_80011518[];
extern char D_8001157C[];
extern char D_800115B0[];
extern char D_80011600[];
extern char D_80011634[];
extern char D_80011660[];
extern char D_8001167C[];
extern char D_80011694[];
extern char D_800116A4[];
extern char D_800116B8[];
extern char D_80011710[];
extern char D_80011730[];
extern char D_80011740[];
extern char D_80011750[];
extern char D_80011758[];
extern char D_80011768[];
extern char D_80011770[];
extern void *ptrs_800E8404[];
extern void *ptrs_800E8420[];

void *ptrs_800E8404[7] = {
    D_80010748,
    D_80010814,
    D_80010888,
    D_8001090C,
    D_80010AE8,
    D_80010D68,
    D_80010C0C,
};

void *ptrs_800E8420[83] = {
    D_80010BE8,
    D_80011130,
    D_80010C50,
    D_80010CE0,
    D_80010CE8,
    D_80010D50,
    D_80010B10,
    D_80010B20,
    D_80010B80,
    D_80010A04,
    D_800110E4,
    D_800110F0,
    D_80010748,
    D_80010DE0,
    D_80010DE8,
    D_80010DF0,
    D_80010DF8,
    D_80010E2C,
    D_80010E34,
    D_80010990,
    D_80010DF0,
    D_80010DF0,
    D_80010B78,
    D_80010A9C,
    D_80010CA0,
    D_80011098,
    D_800111E0,
    D_8001106C,
    D_80010BE0,
    D_800107D4,
    D_80010E5C,
    D_80011148,
    D_8001117C,
    D_80011084,
    D_80011224,
    D_800109A0,
    D_80011258,
    D_8001129C,
    D_80010D1C,
    D_80010AD0,
    D_80010A2C,
    D_800111C0,
    D_80010FA0,
    D_80011020,
    D_80011038,
    D_80011048,
    D_800112E0,
    D_80011304,
    D_80010A54,
    D_800111A0,
    D_80011408,
    D_80011418,
    D_80011428,
    D_80011430,
    D_80011440,
    D_80010748,
    D_80010748,
    D_80010748,
    D_80011600,
    D_80011634,
    D_800114B8,
    D_8001157C,
    D_800115B0,
    D_80010748,
    D_80011518,
    D_800107A4,
    D_8001079C,
    D_80011660,
    D_8001167C,
    D_80011694,
    D_80011460,
    D_800113DC,
    D_80011470,
    D_800116A4,
    D_800116B8,
    D_80011710,
    D_80011730,
    D_80011740,
    D_80011750,
    D_80011758,
    D_80011768,
    D_80011770,
    D_80011770,
};
