// FUNC 8011836c 456 X002
// MATCHING 8011836c 456
#include "spad.h"
#include "TOBJ.H"
typedef struct { unsigned char b0, b1, b2, b3; unsigned short w4; short idx; void **anims; } T12;
extern T12 SEVEN_FRIENDS_NPC_DEFS[];
extern int SPR_DATA[];
extern void FUN_8001fe6c(TObj *); /* AnimLoadDuration */
extern short FUN_8005e420(int, int); /* GetClut */

/* Sets up one of the characters of the Seven Friends event. */
void initSevenFriendsNpc(TObj *o)
{
    o->box0 = SEVEN_FRIENDS_NPC_DEFS[o->subtype].b0;
    o->box1 = SEVEN_FRIENDS_NPC_DEFS[o->subtype].b1;
    o->box2 = SEVEN_FRIENDS_NPC_DEFS[o->subtype].b2;
    o->box3 = SEVEN_FRIENDS_NPC_DEFS[o->subtype].b3;
    o->w1e = SEVEN_FRIENDS_NPC_DEFS[o->subtype].w4;
    o->d3c = SPR_DATA[SEVEN_FRIENDS_NPC_DEFS[o->subtype].idx];
    o->anim = SEVEN_FRIENDS_NPC_DEFS[o->subtype].anims[(unsigned short)o->wb4];
    FUN_8001fe6c(o);
    o->d8c = 0;
    o->b0d = 0;
    if (o->subtype == 9) {
        o->b0d = 1;
        o->w08 = FUN_8005e420(0x90, 0x1f0);
    }
    if (o->subtype == 1) {
        o->b0d = 0x81;
        o->w08 = FUN_8005e420(0x80, 0x1f9);
        o->d3c = ((int*)&SPAD.i304)[0];
    }
    if (o->subtype != 0) o->active = 2;
    o->b0a = 0;
    o->b0f = 0;
    o->step = 0;
    o->category |= 0x80;
    o->b04++;
}
