// FUNC 80120164 320 X000
// MATCHING 80120164 320
// VERSION PCPX_96084 tomba 80040148 320
// ASPSX.PCPX_96084 2.34
extern void a00L4Type18Idle(unsigned char *), a00L4Type18Active(unsigned char *), AnimLoadDuration(unsigned char *), AnimAdvance(unsigned char *);
extern short MulNegSinScaled(int, int);
extern unsigned char *A00_L4_TYPE18_ANIMS;

/* Runs the current step of the area 0 object of layer 4 type 0x18: waiting, carrying the player, or
 * leaving. */
void a00L4Type18Step(unsigned char *o)
{
    unsigned v;
    switch (o[5]) {
    case 0:
        a00L4Type18Idle(o);
        break;
    case 1:
        a00L4Type18Active(o);
        break;
    case 2:
        switch (o[6]) {
        case 0:
            o[0x69] = 0;
            *(unsigned char **)(o + 0x24) = A00_L4_TYPE18_ANIMS;
            *(int *)(o + 0x88) = 0;
            *(unsigned short *)(o + 0x7e) = *(unsigned short *)(o + 0x16);
            AnimLoadDuration(o);
            o[6] = o[6] + 1;
        case 1:
            (*(unsigned short **)(o + 0x40))[1] -= 1;
            v = *(int *)(o + 0x88) + 1;
            *(int *)(o + 0x88) = v;
            *(unsigned short *)(o + 0x16) = *(unsigned short *)(o + 0x7c) + MulNegSinScaled(v & 0xff, 4);
            AnimAdvance(o);
            if ((*(short **)(o + 0x40))[1] < 0x128) {
                (*(short **)(o + 0x40))[1] = 0x128;
                o[5] = 0;
                o[6] = 0;
            }
        }
        break;
    }
}
