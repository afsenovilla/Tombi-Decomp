// VERSION PCPX_96084 tomba 8007AC08 332
// FLAGS -O2 -G0
// ASPSX.PCPX_96084 2.34
#if defined(VERSION_PCPX_96084)
// PrePre 8 version of JP func_80122B3C_slps01144 (bitingPlantSwayStep): the angle is the signed +0x7A >> 8.
typedef struct O {
    char p0[6]; unsigned char state; char p1[0x19]; short timer; char p2[0x5a];
    short velX; unsigned short velY; short velH; char p3[0xa]; int d8c;
} O;

/* Body of the function, kept as an inline function so that the compiled code matches. */
static __inline__ void body(O *o)
{
    short s;
    unsigned char t;
    switch (o->state) {
    case 0:
        o->velH = 0x80;
        o->velX = 4;
        o->d8c = 0;
        o->velY = 0;
        o->timer = 1 - *((unsigned char *)o + 0x6b);
        o->state++;
        break;
    case 1:
        s = o->velH - o->velX;
        o->velH = s;
        if (o->timer != 0)
            s = o->velY - s;
        else
            s = o->velY + s;
        o->velY = s;
        o->d8c = (short)*(volatile unsigned short *)&o->velY >> 8;
        if (o->velH < 1) {
            o->velH = 0;
            o->state = o->state + 1;
        }
        break;
    case 2:
        s = o->velH + o->velX;
        o->velH = s;
        if (o->timer != 0)
            s = o->velY + s;
        else
            s = o->velY - s;
        o->velY = s;
        o->d8c = (short)*(volatile unsigned short *)&o->velY >> 8;
        if (o->velH >= 0x80) {
            o->velH = 0x80;
            o->state = o->state - 1;
            o->timer = 1 - (unsigned short)o->timer;
        }
        break;
    }
}

/* Head of the biting plant swaying like a pendulum. */
void bitingPlantSwayStep(O *o) { body(o); }
#endif
