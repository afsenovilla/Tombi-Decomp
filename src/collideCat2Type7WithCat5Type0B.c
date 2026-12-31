// FUNC 800490ac 324 MAIN0
// MATCHING 800490ac 324
// VERSION SLPM_80165 slpm80165 8004DA84 324
#if defined(VERSION_SLPM_80165)
// Demo version of PAL main0 800490AC (collideCat2Type7WithCat5Type0B.c): tests +3 before the type.
extern int GAME;
extern short CAT2_OBJECT_COUNT;
extern unsigned char **CAT2_OBJECT_LIST;
extern unsigned short CAT5_OBJECT_COUNT;
extern unsigned char **CAT5_OBJECT_LIST;
extern short LIST_COUNTER;
extern void collideCat2Type7Cat5Type0BPair(unsigned char *a, unsigned char *b);

/* In one room (AREA00, section 1): tests carried or thrown type 7 objects against category 5 objects of
 * type 0xB. */
void collideCat2Type7WithCat5Type0B(void)
{
    short n;
    unsigned char **pp, **qq;
    unsigned char *o, *e;
    if (GAME == 0x10000) {
        n = CAT2_OBJECT_COUNT;
        pp = CAT2_OBJECT_LIST;
        while (n != 0) {
            o = *pp++;
            n--;
            if ((o[0] & 3) && o[3] != 0 && o[2] == 7 && o[0xc] == 1 && o[0x69] == 0) {
                qq = CAT5_OBJECT_LIST;
                for (LIST_COUNTER = CAT5_OBJECT_COUNT; LIST_COUNTER != 0; ) {
                    e = *qq++;
                    LIST_COUNTER--;
                    if ((e[0] & 3) && e[2] == 0xb) {
                        collideCat2Type7Cat5Type0BPair(o, e);
                        break;
                    }
                }
            }
        }
    }
}
#else
extern int GAME;
extern short CAT2_OBJECT_COUNT;
extern unsigned char **CAT2_OBJECT_LIST;
extern unsigned short CAT5_OBJECT_COUNT;
extern unsigned char **CAT5_OBJECT_LIST;
extern short LIST_COUNTER;
extern void collideCat2Type7Cat5Type0BPair(unsigned char *a, unsigned char *b);

/* In one room (AREA00, section 1): tests carried or thrown type 7 objects against category 5 objects of
 * type 0xB. */
void collideCat2Type7WithCat5Type0B(void)
{
    short n;
    unsigned char **pp, **qq;
    unsigned char *o, *e;
    if (GAME == 0x10000) {
        n = CAT2_OBJECT_COUNT;
        pp = CAT2_OBJECT_LIST;
        while (n != 0) {
            o = *pp++;
            n--;
            if ((o[0] & 3) && o[2] == 7 && o[3] != 0 && o[0xc] == 1 && o[0x69] == 0) {
                qq = CAT5_OBJECT_LIST;
                for (LIST_COUNTER = CAT5_OBJECT_COUNT; LIST_COUNTER != 0; ) {
                    e = *qq++;
                    LIST_COUNTER--;
                    if ((e[0] & 3) && e[2] == 0xb) {
                        collideCat2Type7Cat5Type0BPair(o, e);
                        break;
                    }
                }
            }
        }
    }
}
#endif
