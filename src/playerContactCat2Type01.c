// FUNC 80125f30 224 X000
// MATCHING 80125f30 224
extern short boxesOverlap(void);
extern int *PLAYER_EXT;

/* Contact of the player with a category 2 type 1 object: slows the player down. */
void playerContactCat2Type01(unsigned char *o, unsigned char *p)
{
    unsigned short u;

    if (boxesOverlap() != 0) {
        p[0x69] = 1;
        if (o[0x9c] == 1 && *(unsigned short *)((char *)PLAYER_EXT + 0x20) == 1) {
            *(short *)((char *)PLAYER_EXT + 0x20) = 0xe;
            *(short *)(o + 0x7e) = -1000;
        }
        u = *(unsigned short *)(o + 0xb2);
        if ((unsigned short)(u + 0x100) > 0x200) {
            if ((short)u < 0) {
                *(unsigned short *)(o + 0xb2) = u + 0x30;
                if ((short)(u + 0x30) > -0x100)
                    *(short *)(o + 0xb2) = -0x100;
            } else {
                *(unsigned short *)(o + 0xb2) = u - 0x30;
                if ((short)(u - 0x30) < 0x100)
                    *(short *)(o + 0xb2) = 0x100;
            }
        }
    }
}
