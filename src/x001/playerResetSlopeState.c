// FUNC 80103774 100 X001
// MATCHING 80103774 100
extern char *BITTEN_OBJECT;
extern void playerSetSlopeTilt(void *, int);

/* Stops the player and tilts them, and the object they hold, by the slope. */
void playerResetSlopeState(char *o)
{
    o[0x69] = 0;
    o[0xac] = 3;
    o[0x9c] = 0;
    *(short *)(o + 0x7c) = 0;
    *(short *)(o + 0x7e) = 0;
    *(short *)(o + 0x80) = 0;
    *(short *)(o + 0x82) = 0;
    *(short *)(o + 0xb2) = 0;
    playerSetSlopeTilt(o, 0);
    *(unsigned int *)(BITTEN_OBJECT + 0x8c) = *(unsigned char *)(o + 0x8c);
}
