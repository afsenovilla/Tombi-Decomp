// FUNC 80118e70 288 X000
// MATCHING 80118e70 288
extern unsigned short GAME;
extern unsigned short CAT2_OBJECT_COUNT_SAVED;
extern short SWAP_INDEX;
typedef struct { unsigned int w; } W;
extern unsigned char **CAT2_OBJECT_LIST_SAVED;

/* Makes a spore cloud stun the Koma pigs that are inside it. */
void a00SporeCloudStunPigs(unsigned char *o)
{
    unsigned char **pp;
    unsigned char *e;

    if (GAME != 0)
        return;
    SWAP_INDEX = CAT2_OBJECT_COUNT_SAVED;
    pp = CAT2_OBJECT_LIST_SAVED;
    while (SWAP_INDEX != 0) {
        e = *pp;
        SWAP_INDEX--;
        pp++;
        if ((((W *)e)->w & 0xffff0000) == 0x1020000) {
            if ((*e & 1) == 0)
                return;
            if ((short)e[4] != 1)
                return;
            if ((unsigned short)(*(unsigned short *)(e + 0x6c) + (-*(unsigned short *)(e + 0x12) + *(unsigned short *)(o + 0x12) + 0x40)) > *(short *)(e + 0x6e) + 0x60)
                return;
            if ((unsigned short)(*(unsigned short *)(e + 0x70) + (-*(unsigned short *)(e + 0x16) + *(unsigned short *)(o + 0x16) + 0x2c)) > *(short *)(e + 0x72) + 0x18)
                return;
            *e = 2;
            e[4] = 2;
            e[5] = 3;
            e[6] = 0;
            return;
        }
    }
}
