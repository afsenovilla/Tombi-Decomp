// FUNC 801139b4 216 X000
// MATCHING 801139b4 216
// probably: player event step: showMessageBoxDirectTimed(13, 2, pos, timer) then waits timer frames; unreferenced
typedef struct V { char c[12]; } V;
typedef struct O {
    char p0[5]; unsigned char f5; unsigned char state;
    char p1[0x10 - 7]; V v;
    char p2[0x20 - 0x1c]; unsigned short timer;
    char p3[0x6a - 0x22]; char f6a;
    char p4[0x90 - 0x6b]; int d90;
} O;
extern void FUN_8001fec0(O *); /* AnimAdvance */
extern int showMessageBoxDirectTimed(int, int, V *, int);

/* Event step of the player: shows a message for a time. No caller found. */
void playerEventTimedMessageStep(O *o)
{
    V v;
    switch (o->state) {
    case 0:
        v = o->v;
        *(unsigned short *)(v.c + 6) = *(unsigned short *)(v.c + 6) - 0x40;
        o->d90 = showMessageBoxDirectTimed(13, 2, &v, (short)o->timer);
        o->state++;
        break;
    case 1:
        FUN_8001fec0(o);
        o->timer--;
        if ((short)o->timer == 0) {
            o->f6a = 0;
            o->f5 = 0;
            o->state = 0;
        }
        break;
    }
}
