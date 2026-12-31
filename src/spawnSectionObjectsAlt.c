// FUNC 8004d260 344 MAIN0
// MATCHING 8004d260 344
typedef struct {
    signed char a;
    unsigned char b;
    unsigned char type;
    unsigned char p[12];
    unsigned char f;
} E4d;
extern E4d ***AREA_SECTION_SPAWN_LISTS[];
extern unsigned short GAME, GAME_SELECTED_SECTION;
extern short AREA_SECTION_COUNTS[];
extern void spawnObjectFromRecord(E4d *e, int k);
extern int testAreaFlagBit(int k);

/* Second copy of spawnSectionObjects, used by another section controller. */
void spawnSectionObjectsAlt(void)
{
    E4d ***t = AREA_SECTION_SPAWN_LISTS[GAME];
    E4d *e;
    short n;
    int k;
    for (e = *t[GAME_SELECTED_SECTION & 7]; e->type < 0xff; e++)
        spawnObjectFromRecord(e, -1);
    n = AREA_SECTION_COUNTS[GAME];
    if (n >= 16)
        n = 15;
    for (e = *t[n]; e->type < 0xff; e++) {
        k = e->f >> 2;
        if (testAreaFlagBit(k) == 0) {
            if (e->a == GAME_SELECTED_SECTION || e->a == ~GAME_SELECTED_SECTION)
                spawnObjectFromRecord(e, k);
        }
    }
}
