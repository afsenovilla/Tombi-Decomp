// FUNC 80102eb4 140 X000
// MATCHING 80102eb4 140
// probably: player bite-attach entry (anim 0x23, wac 3): aligns to the bitten object D_8009D2E8 and goes to state 2; unreferenced
typedef struct O {
    char pad0[6];
    unsigned char state;
    char pad1[0x16 - 7];
    unsigned short y;
    char pad2[0x20 - 0x18];
    short timer;
    char pad3[0x2e - 0x22];
    unsigned short animFrame;
    char pad4[0x40 - 0x30];
    struct H { short pad; unsigned short w; } *h;
    char pad5[0x7c - 0x44];
    short velX;
    short velY;
    char pad6[0x9c - 0x80];
    char b9c;
    char pad7[0xac - 0x9d];
    char wac;
    char pad8[0xba - 0xad];
    unsigned short wba;
} O;
extern O *BITTEN_OBJECT;
extern void PlayerSetAnimIfChanged();
extern void playerSetSlopeTilt();

/* Starts holding a bitten object, turned with it. No caller found. */
void playerBiteEntryAlign(O *o)
{
    O *p;
    o->timer = 0;
    PlayerSetAnimIfChanged(o, 0x23);
    o->wac = 3;
    o->b9c = 0;
    p = BITTEN_OBJECT;
    o->velX = 0;
    o->velY = 0;
    *(unsigned short *)((char *)p + 0x2e) = o->animFrame & 1;
    o->h->w = p->h->w;
    p->y = o->y + o->wba;
    playerSetSlopeTilt(o, 0);
    o->state = 2;
}
